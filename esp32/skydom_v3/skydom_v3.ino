/*
  SKYDOM - ESP32 firmware v13.0  (CASA0019, Data Wizards)
  =====================================================

  WHAT THIS THING IS
    A turntable you put a record on. The record is a place. Flip the toggle and
    Skydom starts listening to that place's sky.

      QEOP        -> live aircraft over Queen Elizabeth Olympic Park
      Royal Docks -> live aircraft over the Royal Docks / London City Airport

    Put a bird token in one of the three seats and that bird sings. When a plane
    is loud enough overhead, the engine takes over and the birdsong is drowned.
    That is the whole point of the piece: you hear what the birds lose.

  THE TWO LIGHT RINGS
    OUTER ring = the sky.    One dot per aircraft, at its real compass bearing.
                             Brighter = closer. Dark when nothing is overhead.
    INNER ring = the birds.  How well you can still hear them.
                             Bright green = clear. Dim amber = a plane is on top.

  CHECK WHAT IS ACTUALLY ON THE BOARD
    The first line of the serial log prints FW_VERSION. If it does not match the
    version you think you flashed, you are debugging a board that is running
    something else - which is exactly what happened on 15 Dec, because every
    version from v10 to v12.2 printed "v10" at boot.

  SINCE v10
    v11    a bird token now BEATS a close plane; the plane ducks it instead of
           silencing it, so you hear the bird lose rather than vanish
    v12    strip split into sky / gap / birds, settable live; all four LEDC
           timers claimed before servo attach, and attach now reports OK/FAILED
    v12.1  the forced arm-down bench override defaults OFF, so the real
           potentiometer on GPIO34 is actually read
    v12.2  W sweeps the servo continuously, for setting the gear mesh
    v12.3  honest version strings, so this cannot happen again
    v12.4  ungeared servo now sweeps the WHOLE compass. It used to cover a
           180 deg window and slam against an end stop for every bearing
           outside it, which looks exactly like a servo that has died.
    v12.5  SOUND IS BACK. v10 shipped with benchArm = true, so armDown was
           forced every loop and every bird button played. v12.1 turned that
           off so the real pot would be read - but the pot reads 0, so armDown
           stayed false and the gate in updateSound() never opened. No sound
           from anything. Forced arm-down now starts ON again, and hands over
           to the real pot automatically the moment the pot shows real travel.
           Also: the servo now sweeps at boot, so you can see whether it is
           alive without typing a thing.
    v12.6  Removed v12.5's pot auto-detect. It watched the pot's min and max
           and released the forced arm-down when the spread passed 400 counts.
           GPIO34 has nothing wired to it, a floating ESP32 ADC pin throws the
           occasional wild sample, and ONE of those at boot switched the
           override off for good - straight back to arm=up and total silence.
           Forced arm-down is now simply ON, as it was in v10. Type 'a' to turn
           it off once a real potentiometer is actually wired to GPIO34.
    v12.7  'D' forces DEMO MODE on demand: one plane circling the site, in and
           out from 1.5 to 10.5 km over a minute. The arm sweeps, the ring
           sweeps, and the sound crosses from birdsong to engine and back,
           continuously. Live aircraft are real but they crawl - at 10 km a
           plane's BEARING barely changes for minutes at a time, so the arm
           looks frozen even though it is tracking correctly. Use D to show
           the piece; press D again for the real sky.
    v12.8  Ring counts set to the strip as actually soldered: 65 sky + 5 dark
           + 50 birds = 120. Trim live with n<total> and g<gap>, then z to see
           the zones. Nothing here is guesswork-proof - run z and believe your
           eyes over these numbers.
    v12.9  S<n> sets the SKY count live. v12.8 let you change the total and the
           gap but not the sky ring, which is the number that decides where a
           bearing lands - so a miscount meant waiting on a rebuild. All three
           are now adjustable from the Serial Monitor.
    v13.0  The sky ring now has a faint IDLE GLOW instead of being pure black
           where there is no aircraft. PLANE_IDLE was 0, so any stretch of sky
           with nothing in it went dead dark - and a dark arc of 15 pixels is
           indistinguishable from 15 broken pixels. Set live with i<n>: i0 is
           the old all-black behaviour, i10 is a soft presence, i30 is bright.

  WHAT CHANGED IN v10 (and why - every one of these was a real bug)
    1. DFPlayer commands are now PACED. v9 sent df.volume() in the same pass as
       df.playMp3Folder(), microseconds apart. The module was still acting on the
       play when the volume arrived, so it aborted and answered ERROR 126. That is
       why the standalone test sketch made sound and the full firmware did not.
       Nothing now sends two commands closer together than DF_GAP_MS.
    2. One DFPlayer command per pass, play before volume, replies read first.
    3. The outer and inner rings are driven separately (was one ring).
    4. Birds respond in ~350 ms instead of 1.2 s.
    5. Carried over from v9.5: adsb.fi calls the array "aircraft", everyone else
       calls it "ac". v9 only looked for "ac" and threw away every aircraft.
    6. Carried over from v9.4: only replay a finished track if the track that
       finished is the one we think is playing (this clone auto-advances).
    7. Carried over from v9.3: df.begin(..., doReset = false). The 0x0C reset
       sends this clone into an error storm.
    8. Carried over from v9.2: readBirds() leaves birdIdx alone when the bench
       console owns it, instead of fighting it every loop.

  BOARD
    esp32 by Espressif, VERSION 2.0.17. Not 3.x - 3.x moved analogRead() onto the
    new ADC driver, which conflicts with the legacy I2S driver this file uses for
    the microphone, and the board aborts at boot with
    "ADC: CONFLICT! driver_ng is not allowed to be used with the legacy driver".
    Board: "ESP32 Dev Module". Copy config.example.h to config.h first.

  LIBRARIES
    Adafruit NeoPixel, ESP32Servo, DFRobotDFPlayerMini, PubSubClient, ArduinoJson v7
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include <ESP32Servo.h>
#include <DFRobotDFPlayerMini.h>
#include <driver/i2s.h>
#include "config.h"

// Printed at boot and in the 3-second status line. If this is not the version
// you think you flashed, the upload did not happen - check that first, before
// you debug anything else.
#define FW_VERSION "v13.5"

// ===================== PINS (ESP32 DevKit) =====================
const int PIN_SITE_SW = 27;        // SPDT toggle: common to pin, one leg to GND
// INMP441: SCK 26, WS 25, SD 33, L/R -> GND, VDD -> 3.3 V (NOT 5 V)
const int PIN_I2S_SCK = 26, PIN_I2S_WS = 25, PIN_I2S_SD = 33;
const int PIN_LEDS  = 13;          // via 300 ohm to the strip's DIN
const int PIN_SERVO = 18;
const int PIN_DF_RX = 16, PIN_DF_TX = 17;   // ESP RX2 <- DF TX ; ESP TX2 -> 1k -> DF RX
const int PIN_POT   = 34;          // tonearm pot wiper (outer legs 3.3 V and GND)
const int N_BIRDS = 3;
const int   PIN_BIRDS[N_BIRDS]  = {19, 21, 22};   // tactile switch to GND, internal pull-ups
// SEAT ORDER IS SET BY THE ENGRAVING ON THE LASER-CUT PLATE, not by the pin order.
// Reading the plate bottom-up from y=36: TUFTED DUCK, MAGPIE, KINGFISHER.
// The SD card is in a different order (0003 kingfisher, 0004 duck, 0005 magpie),
// so seat -> track is a LOOKUP, not an offset. Get this wrong and every single
// button plays the wrong bird, which is the first thing anyone will test.
const char* BIRD_NAMES[N_BIRDS] = {"tufted duck", "eurasian magpie", "kingfisher"};
const int   BIRD_TRACK[N_BIRDS] = {4, 5, 3};
// v13.4: the INNER ring's colour now says WHICH BIRD is singing, and its
// brightness says how much of that song survives. It used to run the same
// green-to-red gradient as the sky dots, so at a glance the two rings looked
// like the same instrument twice.
// NO BLUE-DOMINANT COLOURS HERE. Blue is the dimmest primary to the eye, and
// through the 11 mm air gap and the frosted acrylic it diffuses into a grey
// smudge while red and green stay crisp. Every colour below is red- or
// green-led for that reason.
// THREE palettes. Cycle them live with C in the bench console and pick whichever
// survives your acrylic best - judge it on the built device, not on a screen.
const uint8_t BIRD_PALETTE[3][N_BIRDS][3] = {
  { {255, 170,   0},   // 0  duck      yellow
    {255,  40, 140},   //    magpie    magenta
    {  0, 255, 170} }, //    kingfish  turquoise
  { {255, 110,   0},   // 1  duck      amber   - all three pushed hotter,
    {255, 245, 230},   //    magpie    white     brightest through frosting
    {  60, 255,  40} },//    kingfish  lime
  { {255, 200,   0},   // 2  duck      gold    - widest hue separation
    {255,   0,  60},   //    magpie    red
    {  0, 255, 120} }, //    kingfish  green
};
int palette = 0;

// The inner ring BREATHES when a plane is masking the birds: steady light means
// the song is getting through, and the deeper and faster the pulse the more of
// it is being lost. This is the real differentiator between the two rings - the
// sky ring's dots sit still, this one moves. Tune depth live with B<n> (0-100).
const float BREATH_HZ_MIN = 0.22f;   // clear sky: slow, almost imperceptible
const float BREATH_HZ_MAX = 0.65f;   // drowned: a visible gasp, about 1.5 s
int breathDepth = 80;                // percent of brightness the pulse removes

// ===================== LIGHT RINGS =====================
// Both rings run off ONE WS2812 strip, chained in this order:
//    pixel 0 .. PLANE_LEDS-1   = OUTER ring (the sky), clockwise from north
//    pixel PLANE_LEDS .. end   = INNER ring (the birds), all one colour
// Count the pixels you actually soldered and set these two numbers.
// Fitted a single ring instead? Set BIRD_LEDS = 0. Everything still works; the
// bird state then shows as the colour of the plane dots and nothing else breaks.
// Strip layout, in order along the chain:
//     pixel 0 .. PLANE_LEDS-1                  the SKY ring   (one dot per aircraft)
//     next LED_GAP pixels                      GAP, always dark
//     the rest                                 the BIRD ring  (one colour, brightness = clarity)
// Set these to what you actually soldered. You can also change them live from
// the Serial Monitor with  n<total>  g<gap>  without reflashing - type z to see
// the zones light up (sky red, gap dark, birds green).
#define MAX_LEDS 240
// Counted off the built rings, 15 Dec. If the sky ring turns out to be 67 and
// not 65, two pixels at the end simply stay dark - harmless. If the GAP is
// wrong the bird ring starts in the wrong place, which IS visible, so run 'z'
// and fix it with g<gap> before believing any of this.
int planeLeds = 65;        // outer ring - the sky, one dot per aircraft
int ledGap    = 5;         // dark pixels bridging between the two rings
int birdLeds  = 50;        // inner ring - bird clarity, all one colour
int numLeds   = 120;       // planeLeds + ledGap + birdLeds, kept in step
const int  LED_OFFSET    = 0;      // which outer pixel sits under north
const bool LED_REVERSE   = false;  // true if the outer pixels run anticlockwise
const int  LED_MAX_BRIGHT= 110;    // global cap, keeps current near 1.5 A
// Sky ring where there is NO aircraft. 0 = dead black, which reads as a broken
// strip; a little glow says "this ring is alive, there is just nothing there".
// Aircraft dots still sit on top of it at full brightness. Tune by eye with i<n>.
int planeIdle = 10;
const int  BIRD_DIM      = 18;     // inner ring when the birds are drowned out
const int  BIRD_BRIGHT   = 200;    // inner ring when the birds are clearly audible

// ===================== SETTINGS =====================
const float RANGE_KM  = 30.0;      // aircraft further than this (slant) are ignored
const float SEARCH_NM = 20.0;      // API search radius - same as the AR page
const int   POLL_MS   = 5000;      // how often to ask for aircraft
const float SERVO_BEARING_START = 270;   // bearing that maps to servo 0 deg (W -> N -> E)
const bool  SERVO_REVERSED      = false;
const float SERVO_GEAR          = 1.0;   // 1.0 = direct (180 deg), 2.0 = geared (full 360)
const int   VOL_MIN = 10;          // tonearm just on the record
const int   VOL_MAX = 30;          // tonearm fully in. The DFPlayer scale stops at 30
const int   ARM_DOWN_RAW = 1200;   // pot above this = arm on the record
const int   ARM_END_RAW  = 3600;   // pot here = loudest
const float BIRD_DB = 62.0;        // a songbird at about 10 m
// How far the birdsong is pushed down when a plane is right on top of it, in
// DFPlayer volume steps. The bird NEVER goes silent - you hear it lose, which is
// the whole point. 0 would be the old behaviour (bird cut off entirely).
// v13.2: was 15, which put a fully masked bird at volume 15 - too quiet to carry
// across a showcase hall. At 8 the bird swings 22..30 instead: still audibly
// ducked, but never lost. Tune LIVE with b<n> in the bench console, no reflash.
//   b0  no ducking at all (volume pinned at 30)
//   b8  bird swings 22..30   <- the showcase setting
//   b15 bird swings 15..30   <- the original, more dramatic, much quieter
int birdDuck = 8;
// v13.1: how long before a seated bird's track is re-issued if the module never
// reports that it finished. MUST be longer than your longest bird mp3.
const unsigned long BIRD_REARM_MS = 30000;
// v13.3: if the DFPlayer says nothing at all for this long while a bird is
// seated, rebuild the audio link rather than waiting for someone to hit reset.
const unsigned long AUDIO_STALE_MS = 45000;

// Tracks that are not on the SD card yet. While false the firmware stays silent
// rather than asking for a file that does not exist (DFPlayer error 6).
const bool HAVE_NEEDLE   = false;  // 0001.mp3
const bool HAVE_AMBIENCE = false;  // 0008.mp3 / 0009.mp3

// How long a decision must hold before the speaker acts on it.
const unsigned long SOUND_SETTLE_MS = 350;
// Minimum gap between ANY two commands sent to the DFPlayer. See the note at
// dfPlayTrack(). This number is the single most important one in the file.
const unsigned long DF_GAP_MS = 120;

// Bench console state. Declared up here because updateSound() reads them and is
// defined earlier in the file than the console itself.
// Pretend the tonearm is down so the thing makes sound with no pot wired.
// DEFAULT OFF. While this is on it overwrites potRaw with ARM_END_RAW every
// loop, AFTER readArm() has read the real pot - so a perfectly good pot looks
// dead and the status line reads a constant pot=3600. Turn it on with 'a' only
// when you genuinely have no pot connected.
bool benchArm  = true;
// Continuous servo sweep, for setting the gear mesh with both hands free.
bool sweepMode = false;
int  benchBird = -1;       // -1 = real buttons, 0..2 = force that bird
bool benchEng  = false;    // force the engine track
// Which DFPlayer command to use. Some clones reject some of them.
//   0 = playMp3Folder(track)  -> /mp3/000N.mp3   (the normal one)
//   1 = play(track-1)         -> Nth file on the card
//   2 = loop(track-1)         -> Nth file, repeating
int playMode = 0;

// DFPlayer tracks on the card, in /mp3/
enum { T_NEEDLE = 1, T_ENGINE = 2, T_BIRD0 = 3, T_QEOP_AMB = 8, T_DOCKS_AMB = 9 };
// Per-track volume trim, index = track number. Tune after listening.
const int TRACK_VOL[6] = {0, 0, 0, 0, 0, 0};

struct Site { const char* key; const char* name; double lat, lon; };
Site SITES[2] = {
  {"qeop",  "QEOP",        51.5385, -0.0165},
  {"docks", "Royal Docks", 51.5048,  0.0495},
};

// ===================== STATE =====================
struct Plane { float bearing, horiz_m, alt_m, slant_m, db; char flight[10]; };
const int MAX_PLANES = 24;
Plane planes[MAX_PLANES]; int nPlanes = 0;   // owned by the flight task on core 0
Plane shown[MAX_PLANES];  int nShown = 0;    // the copy the main loop draws from
SemaphoreHandle_t lock;
volatile int  siteIdx  = -1;       // -1 = no record on the turntable
volatile bool demoMode  = false;
volatile bool demoForce = false;   // 'D' in the bench console: ignore the real sky
volatile bool newData  = false;
bool  pubNow   = false;            // publish MQTT state now (the sound changed)
float soundVol = 0.6f;             // 0.3..1.0 from the tonearm, for the AR page

Adafruit_NeoPixel ring(MAX_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
Servo servo;
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini df;
bool dfOk = false;
WiFiClient net;
PubSubClient mqtt(net);

float ambientDb = 45;              // smoothed mic level
int   birdIdx   = -1;              // which bird token is in its seat (-1 = none)
unsigned long birdSince[N_BIRDS]    = {0};
unsigned long birdOffSince[N_BIRDS] = {0};
bool  birdOn[N_BIRDS] = {false};
int   potRaw  = 0;
bool  armDown = false;
float servoPos = 90, servoTarget = 90;
int   playing = 0, wanted = 0;
unsigned long wantedSince = 0;
int   volNow = -1, volTrack = -1;
unsigned long dfLastCmd = 0;       // when we last spoke to the DFPlayer
unsigned long playStarted = 0;     // when the current track was last (re)issued
unsigned long lastDfReply = 0;     // last time the module said ANYTHING back
unsigned long lastRecover = 0;     // last time we rebuilt the audio link
bool  needReplay = false;          // a track finished and should start again

// ===================== SMALL HELPERS =====================
float deg2rad(float d) { return d * PI / 180.0; }
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
uint8_t clamp8(float v) { return v < 0 ? 0 : (v > 255 ? 255 : (uint8_t)v); }

void distBearing(double lat1, double lon1, double lat2, double lon2, float& dist_m, float& brg) {
  double dLat = deg2rad(lat2 - lat1), dLon = deg2rad(lon2 - lon1);
  double a = sin(dLat / 2) * sin(dLat / 2)
           + cos(deg2rad(lat1)) * cos(deg2rad(lat2)) * sin(dLon / 2) * sin(dLon / 2);
  dist_m = 6371000.0 * 2 * atan2(sqrt(a), sqrt(1 - a));
  double y = sin(dLon) * cos(deg2rad(lat2));
  double x = cos(deg2rad(lat1)) * sin(deg2rad(lat2))
           - sin(deg2rad(lat1)) * cos(deg2rad(lat2)) * cos(dLon);
  brg = fmod(atan2(y, x) * 180.0 / PI + 360.0, 360.0);
}

float planeDbAt(float slant_m) {   // jet about 88 dB at 300 m, -6 dB per doubling
  if (slant_m < 150) slant_m = 150;
  return 88.0 - 20.0 * log10f(slant_m / 300.0);
}

// How well the birds can still be heard against a masking level, 0..1.
// 1 = birds clearly win. 0 = completely drowned.
float clarityAgainst(float masker_db) {
  return clampf((BIRD_DB - masker_db + 6.0f) / 12.0f, 0.0f, 1.0f);
}

// The loudest aircraft currently overhead, in dB. 0 if the sky is empty.
float loudestPlaneDb() {
  float loud = 0;
  for (int k = 0; k < nShown; k++) if (shown[k].db > loud) loud = shown[k].db;
  return loud;
}

// Overall birdsong clarity right now, against both the planes and the room.
float birdClarity() {
  float masker = loudestPlaneDb();
  if (ambientDb > masker) masker = ambientDb;
  return clarityAgainst(masker);
}

// name of a track, sent to the AR page so a phone can play the same sound
bool isBirdTrack(int t) {
  for (int i = 0; i < N_BIRDS; i++) if (BIRD_TRACK[i] == t) return true;
  return false;
}

const char* soundKey(int t) {
  if (t == T_ENGINE) return "engine";
  for (int i = 0; i < N_BIRDS; i++) if (BIRD_TRACK[i] == t) return BIRD_NAMES[i];
  if (t == T_QEOP_AMB)  return "qeop";
  if (t == T_DOCKS_AMB) return "docks";
  return "none";
}

// ===================== TALKING TO THE DFPLAYER =====================
// Read this before changing anything below.
//
// The DFPlayer Mini is a slow little thing on a 9600 baud serial line. It needs
// breathing room between commands. v9 of this firmware sent df.volume() in the
// SAME pass as df.playMp3Folder(), microseconds apart, every single time the
// track changed. The module was still acting on the play when the volume
// arrived, so it abandoned the play and answered ERROR 126 (0x7E).
//
// That is why the standalone button test sketch made sound and the full
// firmware did not. The wiring was fine the whole time.
//
// So: every command goes through these three functions, nothing else touches
// df directly, and dfFree() guarantees the gap.
bool dfFree() { return millis() - dfLastCmd >= DF_GAP_MS; }

// The gap is enforced HERE, not by remembering to delay() at every call site.
// updateSound() checks dfFree() first so this never actually blocks in the main
// loop; it is the backstop that makes the rule impossible to break by accident.
void dfWaitGap() {
  unsigned long since = millis() - dfLastCmd;
  if (since < DF_GAP_MS) delay(DF_GAP_MS - since);
}

void dfPlayTrack(int track) {
  if (!dfOk) return;
  dfWaitGap();
  if      (playMode == 0) df.playMp3Folder(track);
  else if (playMode == 1) df.play(track - 1);
  else                    df.loop(track - 1);
  dfLastCmd = millis();
  playStarted = millis();
  Serial.printf("DF -> play track %d (%s)\n", track, soundKey(track));
}

void dfStop() {
  if (!dfOk) return;
  dfWaitGap();
  df.pause();
  dfLastCmd = millis();
  Serial.println("DF -> pause");
}

void dfSetVolume(int v) {
  if (!dfOk) return;
  dfWaitGap();
  df.volume(v);
  dfLastCmd = millis();
  Serial.printf("DF -> volume %d\n", v);
}

// Bench console only: fire one specific command, bypassing playMode.
void dfPlayTrackRaw(uint8_t cmd, int n) {
  if (!dfOk) return;
  dfWaitGap();
  if (cmd == 0x03) df.play(n);
  else             df.playMp3Folder(n);
  dfLastCmd = millis();
  Serial.printf("DF -> raw cmd 0x%02X param %d\n", cmd, n);
}

// Read-only. Safe to call as often as we like; it sends nothing.
void dfDrain() {
  if (!dfOk) return;
  while (df.available()) {
    uint8_t ty = df.readType();
    int val = df.read();
    lastDfReply = millis();               // v13.3: proof the module is still talking
    if (ty == DFPlayerError) Serial.printf("DF <- ERROR %d\n", val);
    else                     Serial.printf("DF <- type %d value %d\n", ty, val);
    // Only restart a track if the one that FINISHED is the one we think is
    // playing. This clone advances to the next file by itself; without this
    // check the firmware and the module race each other through the whole card.
    // v13.1: this clone reports the PHYSICAL file index, not the /mp3 number, so
    // "val == playing" was almost never true and needReplay never fired - a bird
    // played once and the state machine then sat there believing it still was.
    // Accept any finish for the current track, but only after it has been going
    // long enough that this cannot be the module auto-advancing past our command.
    if (ty == DFPlayerPlayFinished && playing >= T_BIRD0
        && (val == playing || millis() - playStarted > 1500)) needReplay = true;
  }
}

// v13.3: everything the board does to the audio path at boot, without rebooting.
// Resetting the ESP32 fixed a stale DFPlayer because setup() rebuilds the serial
// link and re-issues volume and play. This does the same thing in place, so you
// keep Wi-Fi, the flight data and the LED state. Bench key: R
void audioRecover(bool full) {
  lastRecover = millis();
  Serial.println("AUDIO RECOVER");
  if (full) {
    dfSerial.end();
    dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
    delay(600);                           // the HW-247A needs a moment after a re-open
    dfOk = df.begin(dfSerial, false, false);
    delay(200);
  }
  volNow = -1; volTrack = -1;             // force the volume to be re-sent
  dfSetVolume(VOL_MAX);
  if (playing > 0) dfPlayTrack(playing);
  lastDfReply = millis();                 // give it a fresh grace period
  Serial.printf("  dfOk=%s  track=%d\n", dfOk ? "yes" : "no", playing);
}

// ===================== FLIGHTS (runs on core 0) =====================
// CE-Hub-Student blocks the flight APIs directly, which is why the AR page
// relays them through a Cloudflare Worker. The ESP32 does the same. Each source
// is tried direct first, then through the worker. Whichever route answers is
// remembered and tried first next time, so the search cost is paid once.
struct Source { const char* name; const char* fmt; };
const Source SRC[] = {
  { "adsb.lol",       "https://api.adsb.lol/v2/lat/%.4f/lon/%.4f/dist/%.0f" },
  { "adsb.fi",        "https://opendata.adsb.fi/api/v2/lat/%.4f/lon/%.4f/dist/%.0f" },
  { "airplanes.live", "https://api.airplanes.live/v2/point/%.4f/%.4f/%.0f" },
};
const int N_SRC   = sizeof(SRC) / sizeof(SRC[0]);
const int N_ROUTE = N_SRC * 2;     // 0..N_SRC-1 direct, N_SRC.. via the worker
int goodRoute = -1;

static bool unreserved(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
      || c == '-' || c == '_' || c == '.' || c == '~';
}
static void urlEncode(const char* in, char* out, size_t cap) {
  size_t o = 0;
  for (const char* p = in; *p && o + 4 < cap; p++) {
    if (unreserved(*p)) out[o++] = *p;
    else { snprintf(out + o, cap - o, "%%%02X", (unsigned char)*p); o += 3; }
  }
  out[o] = 0;
}
static void buildUrl(int route, int s, char* url, size_t cap) {
  const int si = route % N_SRC;
  char target[160];
  snprintf(target, sizeof(target), SRC[si].fmt, SITES[s].lat, SITES[s].lon, SEARCH_NM);
  if (route < N_SRC) { strlcpy(url, target, cap); return; }
  char enc[360];
  urlEncode(target, enc, sizeof(enc));
  snprintf(url, cap, "%s%s", FLIGHT_PROXY, enc);
}
static const char* routeName(int route) { return route < 0 ? "none" : SRC[route % N_SRC].name; }
static const char* routeVia (int route) { return route < N_SRC ? "direct" : "worker"; }

// One attempt down one route. -1 = the route failed, >= 0 = aircraft kept.
int fetchVia(int route, int s) {
  WiFiClientSecure tls; tls.setInsecure();
  HTTPClient http; http.useHTTP10(true); http.setTimeout(4000);
  char url[420];
  buildUrl(route, s, url, sizeof(url));
  if (!http.begin(tls, url)) return -1;
  http.setUserAgent("skydom (UCL CASA student project)");
  int code = http.GET();
  if (code != 200) { http.end(); return -1; }

  // The filter throws away every field we did not name, so the whole response
  // never has to fit in RAM. It must name BOTH array keys: adsb.fi calls it
  // "aircraft", adsb.lol and airplanes.live call it "ac". Naming only "ac"
  // silently discarded every aircraft adsb.fi ever returned.
  JsonDocument filter;
  JsonObject f1 = filter["ac"][0].to<JsonObject>();
  f1["lat"] = true; f1["lon"] = true; f1["alt_baro"] = true; f1["flight"] = true;
  JsonObject f2 = filter["aircraft"][0].to<JsonObject>();
  f2["lat"] = true; f2["lon"] = true; f2["alt_baro"] = true; f2["flight"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) return -1;

  JsonArray list = doc["ac"].as<JsonArray>();
  if (list.isNull() || list.size() == 0) list = doc["aircraft"].as<JsonArray>();

  Plane tmp[MAX_PLANES]; int n = 0;
  for (JsonObject ac : list) {
    if (n >= MAX_PLANES) break;
    JsonVariant alt = ac["alt_baro"];
    if (!alt.is<float>()) continue;              // "ground", or the field is missing
    Plane p; float d, b;
    distBearing(SITES[s].lat, SITES[s].lon,
                ac["lat"].as<double>(), ac["lon"].as<double>(), d, b);
    p.bearing = b;
    p.horiz_m = d;
    p.alt_m   = alt.as<float>() * 0.3048f;       // feet -> metres
    p.slant_m = sqrtf(d * d + p.alt_m * p.alt_m);
    if (p.slant_m > RANGE_KM * 1000) continue;   // too far to matter
    p.db = planeDbAt(p.slant_m);
    strlcpy(p.flight, ac["flight"] | "?", sizeof(p.flight));
    for (char* c = p.flight; *c; c++) if (*c == ' ') *c = 0;   // trim trailing spaces
    tmp[n++] = p;
  }

  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(planes, tmp, sizeof(Plane) * n);
  nPlanes = n;
  newData = true;
  xSemaphoreGive(lock);
  return n;
}

bool fetchFlights(int s) {
  if (WiFi.status() != WL_CONNECTED) return false;
  bool any = false;
  for (int i = 0; i < N_ROUTE; i++) {
    int route = (goodRoute >= 0) ? (goodRoute + i) % N_ROUTE : i;
    int n = fetchVia(route, s);
    if (n < 0) continue;
    any = true;
    // A route that answers 200 but yields nothing is not proof of an empty sky.
    // Try the other sources before believing it, instead of sticking to it.
    if (n == 0 && i < N_ROUTE - 1) continue;
    if (route != goodRoute) {
      goodRoute = route;
      Serial.printf("Flights via %s (%s) - %d aircraft\n", routeName(route), routeVia(route), n);
    }
    return true;
  }
  return any;
}

// One plane circling, drifting 1.5 -> 10.5 km over about a minute, so the demo
// shows BOTH states: close = engine, far = birdsong.
void demoFlights() {
  float t = millis() / 1000.0f;
  Plane p;
  p.bearing = fmod(t * 12.0f, 360.0f);   // a full circle in 30 s, so it reads as movement
  p.horiz_m = 6000.0f + 4500.0f * sinf(t * 0.105f);
  p.alt_m   = 900;
  p.slant_m = sqrtf(p.horiz_m * p.horiz_m + p.alt_m * p.alt_m);
  p.db      = planeDbAt(p.slant_m);
  strlcpy(p.flight, "DEMO", sizeof(p.flight));
  xSemaphoreTake(lock, portMAX_DELAY);
  planes[0] = p; nPlanes = 1; newData = true;
  xSemaphoreGive(lock);
}

void flightTask(void*) {
  int fails = 0, lastSite = -1;
  unsigned long last = 0;
  for (;;) {
    int s = siteIdx;
    if (s < 0) { lastSite = -1; vTaskDelay(pdMS_TO_TICKS(300)); continue; }
    if (demoForce) {                             // 'D': never ask the API at all
      demoMode = true; demoFlights();
      vTaskDelay(pdMS_TO_TICKS(100)); continue;
    }
    if (demoMode) demoFlights();                 // keep moving between fetch attempts
    if (s != lastSite || millis() - last >= (unsigned long)POLL_MS) {
      lastSite = s; last = millis();
      if (fetchFlights(s)) { fails = 0; demoMode = false; }
      else if (++fails >= 3) demoMode = true;    // no Wi-Fi or API down: keep the demo alive
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// ===================== MICROPHONE =====================
void micBegin() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;   // reading only zeros? try ONLY_RIGHT
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  i2s_pin_config_t pins = {};
  pins.mck_io_num   = I2S_PIN_NO_CHANGE;
  pins.bck_io_num   = PIN_I2S_SCK;
  pins.ws_io_num    = PIN_I2S_WS;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num  = PIN_I2S_SD;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
}

// dB SPL = dBFS + 120 (INMP441 reads -26 dBFS at 94 dB SPL)
void micUpdate() {
  static int32_t buf[512];
  size_t got = 0;
  if (i2s_read(I2S_NUM_0, buf, sizeof(buf), &got, 0) != ESP_OK || got == 0) return;
  int n = got / 4;
  if (n <= 0) return;
  double mean = 0;
  for (int i = 0; i < n; i++) mean += (buf[i] >> 8);
  mean /= n;
  double sq = 0;
  for (int i = 0; i < n; i++) { double v = (buf[i] >> 8) - mean; sq += v * v; }
  double rms = sqrt(sq / n);
  if (rms < 1) return;
  float spl = 20.0 * log10(rms / 8388608.0) + 120.0;
  ambientDb = 0.9f * ambientDb + 0.1f * spl;
}

// ===================== INPUTS =====================
void readSite() {                  // the toggle picks the site (no NFC reader fitted)
  int s = digitalRead(PIN_SITE_SW) == LOW ? 0 : 1;
  if (s == siteIdx) return;
  siteIdx = s;
  xSemaphoreTake(lock, portMAX_DELAY);
  nPlanes = 0; newData = false;
  xSemaphoreGive(lock);
  nShown = 0;
  Serial.printf("Site -> %s\n", SITES[s].name);
}

void readBirds() {
  if (benchBird >= 0) return;      // the bench console owns birdIdx; don't fight it
  int newest = -1;
  unsigned long newestT = 0;
  for (int i = 0; i < N_BIRDS; i++) {
    bool raw = digitalRead(PIN_BIRDS[i]) == LOW;
    if (raw) birdOffSince[i] = 0;
    else if (birdOffSince[i] == 0) birdOffSince[i] = millis();
    // Hold the bird for 250 ms after release, so contact bounce on letting go
    // does not retrigger the track.
    bool on = raw || (birdOffSince[i] != 0 && millis() - birdOffSince[i] < 250);
    if (on && !birdOn[i]) birdSince[i] = millis();
    birdOn[i] = on;
    if (on && millis() - birdSince[i] > 80 && birdSince[i] >= newestT) {
      newest = i; newestT = birdSince[i];
    }
  }
  if (newest != birdIdx) {
    birdIdx = newest;
    playing = -1;          // v13.1: force updateSound() to re-issue. Without this,
                           // pressing the seat whose track the firmware THINKS is
                           // already playing sent no command at all.
    Serial.printf("Bird: %s\n", birdIdx < 0 ? "none" : BIRD_NAMES[birdIdx]);
  }
}

void readArm() {
  int raw = analogRead(PIN_POT);
  potRaw = (int)(0.8f * potRaw + 0.2f * raw);

  // There is deliberately NO auto-detect here. v12.5 tried to spot a real pot
  // by watching its travel and releasing benchArm; GPIO34 is floating, a
  // floating ADC throws wild samples, and one of them killed the override and
  // every sound with it. benchArm is changed by the 'a' key and nothing else.

  bool down = potRaw > ARM_DOWN_RAW + (armDown ? -60 : 60);   // hysteresis
  if (down != armDown) {
    armDown = down;
    Serial.printf("Tonearm %s (pot raw %d)\n", down ? "DOWN" : "UP", potRaw);
  }
}

// ===================== LIGHTS =====================
void drawRings() {
  static float glow[MAX_LEDS][3];
  float tgt[MAX_LEDS][3];
  for (int i = 0; i < numLeds; i++) { tgt[i][0] = 0; tgt[i][1] = 0; tgt[i][2] = 0; }

  const int s = siteIdx;
  const float t = millis() / 1000.0f;

  // ---- SKY RING: pixels 0 .. planeLeds-1 -----------------------------------
  if (s < 0) {
    for (int i = 0; i < planeLeds; i++) {
      float b = 5.0f + 4.0f * sinf(t * 1.2f + i * 0.12f);
      tgt[i][0] = b; tgt[i][1] = b * 0.7f; tgt[i][2] = b * 0.4f;
    }
  } else {
    for (int i = 0; i < planeLeds; i++) {
      tgt[i][0] = planeIdle; tgt[i][1] = planeIdle; tgt[i][2] = planeIdle * 1.15f;
    }
    for (int k = 0; k < nShown; k++) {
      Plane& p = shown[k];
      // BRIGHTNESS = HOW LOUD IT IS, not how near. db already folds in altitude,
      // because slant distance is the hypotenuse of ground range and height - so
      // a jet at 10 km but only 600 m up outshines one directly overhead at 11 km.
      float lvl = clampf((p.db - 42.0f) / (88.0f - 42.0f), 0.0f, 1.0f);
      lvl = powf(lvl, 1.25f) * 255.0f;
      // COLOUR = what it is doing to the birds, warmed further by how low it is.
      float m   = 1.0f - clarityAgainst(p.db);
      float low = clampf(1.0f - p.alt_m / 3000.0f, 0.0f, 1.0f);
      float heat = clampf(m * 0.75f + low * 0.25f, 0.0f, 1.0f);
      float r = 40.0f + 215.0f * heat;
      float g = 255.0f - 195.0f * heat;
      float b = 95.0f -  80.0f * heat;
      int idx = (int)lroundf(p.bearing / 360.0f * planeLeds) % planeLeds;
      int spread = planeLeds >= 40 ? 2 : 1;          // a wider dot on a denser ring
      for (int d = -spread; d <= spread; d++) {
        int jx = (idx + d + planeLeds) % planeLeds;
        float w = (d == 0) ? 1.0f : (abs(d) == 1 ? 0.45f : 0.18f);
        float rr = r * lvl / 255.0f * w, gg = g * lvl / 255.0f * w, bb = b * lvl / 255.0f * w;
        if (rr > tgt[jx][0]) tgt[jx][0] = rr;
        if (gg > tgt[jx][1]) tgt[jx][1] = gg;
        if (bb > tgt[jx][2]) tgt[jx][2] = bb;
      }
    }
  }

  // ---- GAP: planeLeds .. planeLeds+ledGap-1 stays black --------------------

  // ---- BIRD RING: planeLeds+ledGap .. numLeds-1 ----------------------------
  int b0 = planeLeds + ledGap;
  if (birdLeds > 0 && b0 < numLeds) {
    float level = 0, r = 0, g = 0, b = 0;
    if (s >= 0 && birdIdx >= 0) {
      float clarity = birdClarity();
      // v13.5: the base no longer collapses to near-black when masked - the
      // BREATH carries that signal now. A ring that is both dim AND pulsing
      // just reads as a broken strip; one that stays present and gasps reads
      // as a song being interrupted, which is the thing we are showing.
      level = BIRD_DIM + (BIRD_BRIGHT - BIRD_DIM) * (0.45f + 0.55f * clarity);
      r = BIRD_PALETTE[palette][birdIdx][0];
      g = BIRD_PALETTE[palette][birdIdx][1];
      b = BIRD_PALETTE[palette][birdIdx][2];
      // normalise to the strongest channel so `level` alone sets brightness
      float mx = r; if (g > mx) mx = g; if (b > mx) mx = b;
      if (mx > 0) { r /= mx; g /= mx; b /= mx; }

      // ---- THE BREATH ----
      static float breathPhase = 0;
      static unsigned long breathLast = 0;
      unsigned long nowMs = millis();
      float dt = breathLast ? (nowMs - breathLast) / 1000.0f : 0.0f;
      breathLast = nowMs;
      if (dt > 0.2f) dt = 0.2f;              // after any stall, do not jump
      float mask = 1.0f - clarity;           // 0 = clear, 1 = drowned
      float hz = BREATH_HZ_MIN + (BREATH_HZ_MAX - BREATH_HZ_MIN) * mask;
      breathPhase += 2.0f * PI * hz * dt;
      if (breathPhase > 2.0f * PI) breathPhase -= 2.0f * PI;
      float depth = (breathDepth / 100.0f) * mask;
      level *= 1.0f - depth * (0.5f - 0.5f * cosf(breathPhase));
    }
    for (int i = b0; i < numLeds; i++) {
      tgt[i][0] = r * level; tgt[i][1] = g * level; tgt[i][2] = b * level;
    }
  }

  for (int i = 0; i < numLeds; i++) {
    for (int c = 0; c < 3; c++) glow[i][c] += (tgt[i][c] - glow[i][c]) * 0.15f;
    int px = i;
    if (i < planeLeds) {
      px = LED_REVERSE ? (planeLeds - i) % planeLeds : i;
      px = (px + LED_OFFSET) % planeLeds;
    }
    ring.setPixelColor(px, ring.Color(clamp8(glow[i][0]), clamp8(glow[i][1]), clamp8(glow[i][2])));
  }
  ring.show();
}

void zoneTest() {
  ring.clear();
  for (int i = 0; i < planeLeds; i++) ring.setPixelColor(i, ring.Color(70, 0, 0));
  ring.show(); delay(900);
  for (int i = planeLeds + ledGap; i < numLeds; i++) ring.setPixelColor(i, ring.Color(0, 70, 0));
  ring.show(); delay(1400);
  ring.clear(); ring.show();
  Serial.printf("zones: sky 0-%d | gap %d-%d dark | birds %d-%d | total %d\n",
                planeLeds - 1, planeLeds, planeLeds + ledGap - 1,
                planeLeds + ledGap, numLeds - 1, numLeds);
}

// ===================== THE PLANE MODEL =====================
int nearestPlane() {
  if (nShown <= 0) return -1;
  int best = 0;
  for (int k = 1; k < nShown; k++) if (shown[k].slant_m < shown[best].slant_m) best = k;
  return best;
}

void aimServo() {
  float target = 90;                      // nothing overhead: rest pointing north
  int best = (siteIdx >= 0) ? nearestPlane() : -1;
  if (best >= 0) {
    if (SERVO_GEAR >= 1.9f) {
      target = shown[best].bearing / 2.0f;              // geared 2:1 -> full 360
    } else {
      // No gears: squeeze the whole compass into the servo's 180 deg of travel.
      // 2 deg of sky per 1 deg of arm. The arm is then always pointing at
      // something and always moving, which reads far better than being exactly
      // right over half the sky and jammed against a stop over the other half.
      float rel = fmod(shown[best].bearing - SERVO_BEARING_START + 720.0f, 360.0f);
      target = rel / 2.0f;
    }
  }
  if (SERVO_REVERSED) target = 180 - target;
  servoTarget = clampf(target, 0, 180);
  float step = 1.2f;                      // gentle glide, about 36 deg a second
  if (fabsf(servoTarget - servoPos) <= step) servoPos = servoTarget;
  else servoPos += (servoTarget > servoPos) ? step : -step;
  servo.write((int)servoPos);
}

// ===================== SOUND =====================
// Called four times a second. It does exactly two things:
//   1. work out what SHOULD be coming out of the speaker
//   2. send AT MOST ONE command to the DFPlayer, never inside its recovery gap
void updateSound() {
  dfDrain();                              // always read replies first; sends nothing

  // ---- 1. what should be playing ----
  int want = 0;
  if (siteIdx >= 0 && armDown) {
    float loud = loudestPlaneDb();
    // A token in a seat ALWAYS wins. Someone has just put a bird down and they
    // must hear that bird. The plane does not silence it, it DUCKS it - see the
    // volume block below. Previously the plane check came first, and with 20+
    // aircraft over London there is almost always one close enough, so the birds
    // never played at all.
    if      (benchEng)                     want = T_ENGINE;
    else if (birdIdx >= 0)                 want = BIRD_TRACK[birdIdx];
    else if (loud > max(ambientDb, BIRD_DB)) want = T_ENGINE;   // empty seats: the sky wins
    else if (HAVE_AMBIENCE)                want = (siteIdx == 0) ? T_QEOP_AMB : T_DOCKS_AMB;
    else                                   want = 0;            // nothing to play: silence
  }
  if (want != wanted) { wanted = want; wantedSince = millis(); pubNow = true; }

  soundVol = (map(constrain(potRaw, ARM_DOWN_RAW, ARM_END_RAW),
                  ARM_DOWN_RAW, ARM_END_RAW, VOL_MIN, VOL_MAX) - VOL_MIN)
             / (float)(VOL_MAX - VOL_MIN) * 0.7f + 0.3f;

  if (!dfOk) return;                      // no module: the AR page still plays the sound
  if (!dfFree()) return;                  // still inside the gap - say nothing this pass

  // ---- 2. one command, in priority order ----
  if (wanted != playing && millis() - wantedSince >= SOUND_SETTLE_MS) {
    if (wanted == 0) dfStop(); else dfPlayTrack(wanted);
    playing = wanted;
    needReplay = false;
    volTrack = -1;                        // volume gets refreshed on the NEXT pass
    return;
  }
  if (needReplay && playing > 0) {
    needReplay = false;
    dfPlayTrack(playing);
    return;
  }
  // v13.1 backstop. If the clone sends no usable finish report at all, a seated
  // bird would still fall silent forever. Re-issue it on a timer. Set this
  // LONGER than your longest bird mp3 or you will cut the file off mid-song.
  if (isBirdTrack(playing) && millis() - playStarted > BIRD_REARM_MS) {
    dfPlayTrack(playing);
    volTrack = -1;         // re-assert the ducked volume on the next pass
    return;
  }
  // v13.3 STALE GUARD. The module normally chatters back constantly. If a bird
  // is seated and it has said nothing at all for AUDIO_STALE_MS, the link has
  // gone - which is what you were fixing by resetting the board. Rebuild it in
  // place instead. Light recovery only (no UART restart), so it costs no stall.
  if (birdIdx >= 0 && millis() - lastDfReply > AUDIO_STALE_MS
                   && millis() - lastRecover > AUDIO_STALE_MS) {
    audioRecover(false);
    return;
  }
  int vol = map(constrain(potRaw, ARM_DOWN_RAW, ARM_END_RAW),
                ARM_DOWN_RAW, ARM_END_RAW, VOL_MIN, VOL_MAX);
  if (playing > 0 && playing < 6) vol += TRACK_VOL[playing];
  // THE MASKING. A bird is quieter the closer a plane is. This is the thing the
  // whole piece is about, and until now it was a hard cut rather than a fade.
  if (isBirdTrack(playing)) vol -= (int)lroundf((1.0f - birdClarity()) * birdDuck);
  vol = constrain(vol, 0, 30);
  if (abs(vol - volNow) >= 2 || playing != volTrack) {
    dfSetVolume(vol);
    volNow = vol; volTrack = playing;
  }
}

// ===================== NETWORK =====================
void wifiBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Wi-Fi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(250); Serial.print("."); }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected"
                                               : " not connected (demo mode until it joins)");
}

void mqttLoop() {
  static unsigned long lastTry = 0, lastPub = 0;
  if (WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected()) {
    if (millis() - lastTry < 5000) return;
    lastTry = millis();
    String id = "skydom-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    bool ok = strlen(MQTT_USER) ? mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS)
                                : mqtt.connect(id.c_str());
    Serial.println(ok ? "MQTT connected" : "MQTT connect failed");
    if (!ok) return;
  }
  mqtt.loop();
  if (!pubNow && millis() - lastPub < 5000) return;
  lastPub = millis(); pubNow = false;

  JsonDocument j;
  j["site"]    = siteIdx < 0 ? "none" : SITES[siteIdx].key;
  j["record"]  = siteIdx >= 0;
  j["bird"]    = birdIdx < 0 ? "none" : BIRD_NAMES[birdIdx];
  j["db"]      = roundf(ambientDb * 10) / 10;
  j["planes"]  = nShown;
  j["demo"]    = (bool)demoMode;
  j["src"]     = demoMode ? "demo" : routeName(goodRoute);
  j["sound"]   = soundKey(wanted);
  j["clarity"] = roundf(birdClarity() * 100) / 100;
  j["vol"]     = roundf(soundVol * 100) / 100;
  j["arm"]     = armDown;
  int best = nearestPlane();
  if (best >= 0) {
    j["nearest_km"]      = roundf(shown[best].slant_m / 100) / 10;
    j["nearest_alt_ft"]  = (int)(shown[best].alt_m / 0.3048f);
    j["nearest_bearing"] = (int)shown[best].bearing;
    j["nearest_flight"]  = shown[best].flight;
    j["plane_db"]        = roundf(shown[best].db * 10) / 10;
  }
  char out[448];
  size_t len = serializeJson(j, out, sizeof(out));
  mqtt.publish((String(MQTT_PREFIX) + "/state").c_str(), (const uint8_t*)out, len, true);
}

// ===================== BENCH CONSOLE =====================
// Drive the whole thing from the Serial Monitor with almost nothing wired.
// Harmless to leave in: it only acts when you type.
void benchHelp() {
  Serial.println();
  Serial.println("  --- bench console ---");
  Serial.println("   0  kingfisher    1  tufted duck    2  magpie");
  Serial.println("   e  engine        n  nothing        s  stop");
  Serial.println("   a  toggle forced tonearm-down (no pot needed)");
  Serial.println("   t  replay the current track        v25  volume 0-30");
  Serial.println("   m  cycle play method   p1..p9 raw play(index)   f1..f9 raw /mp3 file");
  Serial.println("   w  sweep the servo once      W  sweep forever (set the gear mesh)");
  Serial.println("   z  show LED zones   n<total> set pixel count   g<gap> set the gap");
  Serial.println("   D  DEMO MODE on/off - one plane circling. USE THIS TO SHOW THE PIECE");
  Serial.println("   S<n> sky pixel count    n<total> all pixels    g<gap> dark pixels");
  Serial.println("   i<n> sky idle glow 0-120 (0 = dark where no aircraft)");
  Serial.println("   b<n> bird ducking depth 0-20 (b8 = volume 22..30, LOUD)");
  Serial.println("   R  REBUILD THE AUDIO LINK - use this instead of resetting the board");
  Serial.println("   C  cycle bird palette      B<n> breath depth 0-100 (B0 = no pulse)");
  Serial.println("   L  enableLoopAll       ?  this help");
  const char* names[3] = {"playMp3Folder 0x12", "play index 0x03", "loop index 0x08"};
  Serial.printf("   play method: %s   forced arm-down: %s\n\n",
                names[playMode], benchArm ? "ON" : "off");
}

void benchConsole() {
  static bool shown_once = false;
  if (!shown_once) { shown_once = true; benchHelp(); }
  if (!Serial.available()) {
    // bench overrides still have to be applied every pass
    if (benchArm)       { armDown = true; potRaw = ARM_END_RAW; }
    if (benchBird >= 0) birdIdx = benchBird;
    if (benchEng)       birdIdx = -1;
    return;
  }
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (c == "?") {
    benchHelp();
  } else if (c == "a") {
    benchArm = !benchArm;
    Serial.printf("forced arm-down %s\n", benchArm ? "ON" : "off");
  } else if (c == "n") {
    benchBird = -1; benchEng = false; Serial.println("-> nothing");
  } else if (c == "e") {
    benchEng = true; benchBird = -1; Serial.println("-> engine");
  } else if (c == "s") {
    dfStop();
  } else if (c == "t") {
    if (playing > 0) dfPlayTrack(playing); else Serial.println("nothing is playing");
  } else if (c == "W") {
    sweepMode = !sweepMode;
    Serial.printf("continuous sweep %s - watch the SPLINE, not the plane\n",
                  sweepMode ? "ON" : "off");
    if (!sweepMode) { servoPos = servoTarget = 90; servo.write(90); }
  } else if (c == "w") {        // sweep the servo: is it wired and powered at all?
    Serial.println("servo sweep 0 -> 180 -> 90");
    for (int a = 0; a <= 180; a += 5) { servo.write(a); delay(25); }
    for (int a = 180; a >= 90; a -= 5) { servo.write(a); delay(25); }
    servoPos = servoTarget = 90;
  } else if (c == "D") {
    demoForce = !demoForce;
    if (!demoForce) { demoMode = false; }
    Serial.printf("DEMO MODE %s - %s\n", demoForce ? "ON" : "off",
                  demoForce ? "one plane circling, the real sky is ignored"
                            : "back to live aircraft");
  } else if (c == "z") {
    zoneTest();
  } else if (c.startsWith("n")) {
    int v = constrain(c.substring(1).toInt(), 1, MAX_LEDS);
    numLeds = v; birdLeds = numLeds - planeLeds - ledGap;
    if (birdLeds < 0) birdLeds = 0;
    Serial.printf("total %d  sky %d  gap %d  birds %d\n", numLeds, planeLeds, ledGap, birdLeds);
    zoneTest();
  } else if (c.startsWith("g")) {
    ledGap = constrain(c.substring(1).toInt(), 0, 40);
    birdLeds = numLeds - planeLeds - ledGap;
    if (birdLeds < 0) birdLeds = 0;
    Serial.printf("total %d  sky %d  gap %d  birds %d\n", numLeds, planeLeds, ledGap, birdLeds);
    zoneTest();
  } else if (c.startsWith("S")) {
    planeLeds = constrain(c.substring(1).toInt(), 1, MAX_LEDS);
    birdLeds  = numLeds - planeLeds - ledGap;
    if (birdLeds < 0) birdLeds = 0;
    Serial.printf("total %d  sky %d  gap %d  birds %d\n", numLeds, planeLeds, ledGap, birdLeds);
    zoneTest();
  } else if (c.startsWith("i")) {
    planeIdle = constrain(c.substring(1).toInt(), 0, 120);
    Serial.printf("sky idle glow = %d (0 = black where no aircraft)\n", planeIdle);
  } else if (c.startsWith("b")) {
    birdDuck = constrain(c.substring(1).toInt(), 0, 20);
    volTrack = -1;                        // re-send the volume on the next pass
    Serial.printf("bird duck = %d  ->  a bird now swings between volume %d and %d\n",
                  birdDuck, VOL_MAX - birdDuck, VOL_MAX);
  } else if (c == "C") {
    palette = (palette + 1) % 3;
    Serial.printf("palette %d\n", palette);
  } else if (c.startsWith("B")) {
    breathDepth = constrain(c.substring(1).toInt(), 0, 100);
    Serial.printf("breath depth = %d%% (0 = steady, 80 = default)\n", breathDepth);
  } else if (c == "R") {
    audioRecover(true);
  } else if (c == "L") {
    if (dfOk) { dfWaitGap(); df.enableLoopAll(); dfLastCmd = millis();
                Serial.println("DF -> enableLoopAll"); }
  } else if (c == "m") {
    playMode = (playMode + 1) % 3;
    playing = -1;                         // force the next pass to re-send
    const char* names[3] = {"playMp3Folder 0x12", "play index 0x03", "loop index 0x08"};
    Serial.printf("-> play method %d: %s\n", playMode, names[playMode]);
  } else if (c.startsWith("p")) {
    dfPlayTrackRaw(0x03, c.substring(1).toInt());
  } else if (c.startsWith("f")) {
    dfPlayTrackRaw(0x12, c.substring(1).toInt());
  } else if (c.startsWith("v")) {
    int v = constrain(c.substring(1).toInt(), 0, 30);
    dfSetVolume(v); volNow = v;
  } else if (c.length() == 1 && c[0] >= '0' && c[0] <= '2') {
    benchBird = c[0] - '0'; benchEng = false;
    playing = -1;          // v13.1: same reason as readBirds() - always re-issue
    Serial.printf("-> %s\n", BIRD_NAMES[benchBird]);
  }
  if (benchArm)       { armDown = true; potRaw = ARM_END_RAW; }
  if (benchBird >= 0) birdIdx = benchBird;
  if (benchEng)       birdIdx = -1;
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=======================================");
  Serial.printf ("  SKYDOM  firmware %s\n", FW_VERSION);
  Serial.printf ("  built %s %s\n", __DATE__, __TIME__);
  Serial.println("=======================================");

  lock = xSemaphoreCreateMutex();
  pinMode(PIN_SITE_SW, INPUT_PULLUP);
  for (int i = 0; i < N_BIRDS; i++) pinMode(PIN_BIRDS[i], INPUT_PULLUP);
  analogReadResolution(12);

  ring.begin();
  ring.setBrightness(LED_MAX_BRIGHT);
  ring.clear();
  ring.show();
  zoneTest();                             // sky red, gap dark, birds green

  // ESP32Servo wants its LEDC timers claimed before attach. Claiming only timer 0
  // can leave attach() with no channel, which fails SILENTLY and the servo never
  // twitches - with no error anywhere.
  ESP32PWM::allocateTimer(0); ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2); ESP32PWM::allocateTimer(3);
  servo.setPeriodHertz(50);
  int servoCh = servo.attach(PIN_SERVO, 500, 2400);
  Serial.printf("Servo attach on GPIO%d -> %s (channel %d)\n",
                PIN_SERVO, servoCh > 0 ? "OK" : "FAILED", servoCh);
  // Sweep at boot. If the horn does not move during this, the fault is power or
  // wiring - the firmware has done everything it can do.
  Serial.println("Servo self-test: sweeping. Watch the horn.");
  for (int a = 90;  a >= 20;  a -= 3) { servo.write(a); delay(12); }
  for (int a = 20;  a <= 160; a += 3) { servo.write(a); delay(12); }
  for (int a = 160; a >= 90;  a -= 3) { servo.write(a); delay(12); }
  Serial.println("Servo self-test done. No movement here = power or wiring, not code.");
  servo.write(90);

  // --- DFPlayer ---
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  delay(2000);                            // the HW-247A is slow to wake
  // isACK = false is REQUIRED on the HW-247A / GD3200B clone. Note that with
  // isACK false, begin() returns true even with nothing connected - so dfOk is
  // not proof the module is there. Judge it by sound.
  // doReset = false: the 0x0C reset sends this clone into an error storm and
  // leaves it remounting the SD card while the first commands arrive.
  dfOk = df.begin(dfSerial, false, false);
  delay(500);
  dfSetVolume(VOL_MAX);
  Serial.println("DFPlayer init done (no reset sent)");
  Serial.println("Self test: kingfisher should play now. Silence here means wiring.");
  if (benchArm)
    Serial.println("Tonearm: forced DOWN so the buttons work with no pot fitted. Move a real pot and it takes over by itself; 'a' toggles.");
  else
    Serial.println("Tonearm: reading the real potentiometer on GPIO34. Type 'a' to fake it instead.");
  dfPlayTrack(T_BIRD0);
  playing = T_BIRD0; wanted = T_BIRD0; wantedSince = millis();

  micBegin();
  wifiBegin();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  xTaskCreatePinnedToCore(flightTask, "flights", 16384, NULL, 1, NULL, 0);
}

// ===================== LOOP =====================
void loop() {
  static unsigned long tSite = 0, tFrame = 0, tSnd = 0, tDbg = 0;
  unsigned long now = millis();

  if (now - tSite > 250) { tSite = now; readSite(); }
  readBirds();
  readArm();
  micUpdate();
  benchConsole();

  if (newData) {                          // take a copy of the latest flights
    xSemaphoreTake(lock, portMAX_DELAY);
    memcpy(shown, planes, sizeof(Plane) * nPlanes);
    nShown = nPlanes;
    newData = false;
    xSemaphoreGive(lock);
  }
  if (siteIdx < 0) nShown = 0;

  if (now - tFrame > 33) {
    tFrame = now;
    drawRings();
    if (sweepMode) {                      // ignore the aircraft, just sweep end to end
      static float sp = 90; static int dir = 1;
      sp += dir * 1.8f;
      if (sp >= 180) { sp = 180; dir = -1; }
      if (sp <= 0)   { sp = 0;   dir =  1; }
      servoPos = servoTarget = sp;
      servo.write((int)sp);
    } else aimServo();
  }
  if (now - tSnd   > 250) { tSnd  = now; updateSound(); }
  mqttLoop();

  if (now - tDbg > 3000) {
    tDbg = now;
    Serial.printf("[%s] site=%s planes=%d via=%s ambient=%.1f dB clarity=%.2f pot=%d arm=%s bird=%s sound=%s vol=%d servo=%d->%d%s\n",
      FW_VERSION,
      siteIdx < 0 ? "none" : SITES[siteIdx].name,
      nShown,
      demoMode ? "demo" : routeName(goodRoute),
      ambientDb,
      birdClarity(),
      potRaw,
      armDown ? (benchArm ? "down(forced)" : "down") : "up",
      birdIdx < 0 ? "none" : BIRD_NAMES[birdIdx],
      soundKey(playing),
      volNow, (int)servoPos, (int)servoTarget,
      demoMode ? " [DEMO]" : "");
  }
}
