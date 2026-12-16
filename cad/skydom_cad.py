"""
Skydom turntable — parametric CAD v2 (hidden servo arm + magnetic plane) (all units mm).
Change the numbers in PARAMETERS after measuring the real parts, then run:
    pip install trimesh manifold3d numpy shapely
    python3 skydom_cad.py
It writes STL files (print-ready orientation) and a laser SVG for the diffuser.

Stack (README §8): top plate 3 mm with a 2 mm rebate so the 2 mm frosted acrylic sits flush,
10-12 mm air gap, LED ring facing up, electronics in the base.
"""
import math, numpy as np, trimesh
from trimesh.creation import box, cylinder, annulus, extrude_polygon, revolve
from shapely.geometry import Polygon, Point, box as shapely_box
from shapely.affinity import rotate as srot, translate as stran

# ---------------- PARAMETERS (measure and update) ----------------
PLATE_W, PLATE_D, PLATE_T = 240.0, 200.0, 3.0   # v7: bigger (CORE One bed is 250 x 220)
C = (100.0, 100.0)            # platter centre (x from left, y from front)
PIVOT = (166.0, 170.0)        # v10: pulled inside, per the sketch (was 200, 172)
SWITCH = (26.0, 180.0)        # v10: toggle is BACK (top-left, orange dome cap). Firmware reads GPIO 27.
# v8: swappable records. Each record (ripple disc) has an NTAG213 sticker (25 mm) in a pocket underneath; an RC522 reader
# glued under the plate's centre reads it through ~3 mm of plastic. The record drops into a shallow pocket that centres it.
REC_R = 40.0                  # record radius (Ø80)
REC_POCKET = (40.4, 1.0)      # pocket in the plate centre: radius, depth
TAG_D, TAG_T = 26.0, 0.5      # sticker pocket under each record
RC522 = (60.4, 40.4)          # reader board footprint (MEASURE yours)
# v5: 5 bird slots down the right edge (Robin, Blackbird, Wren, Great tit, Kingfisher). A bird token with a magnet in its base
# closes the reed switch glued under its slot, and the DFPlayer plays that bird.
# v10: THREE bird buttons (kingfisher, magpie, tufted duck), grouped close as in the sketch,
# over the 6 x 6 mm TACTILE switches already wired to GPIO 19 / 21 / 22. Not reed switches.
BIRD_SLOTS = [(196.0, 36.0 + 18.0 * i) for i in range(3)]
SLOT_D, SLOT_DEPTH = 14.0, 1.0              # token seat on top
TACT_HOLE = 5.5                             # plunger pokes through
TACT_BODY, TACT_POCKET = 7.2, 3.0           # pocket under the plate locating the switch body
TOKEN_MAG_D, TOKEN_MAG_T = 6.0, 2.0          # 6 x 2 mm magnet in each bird's base
# LEDs: "strip" = BTF WS2812 ECO 144/m strip wrapped round a drum (v3, what Namita bought), "ring" = WS2812B ring
LED_MODE = "strip"
STRIP_W = 12.0                # strip width (MEASURE: 144/m strips are usually 10-12 mm)
DRUM_R, DRUM_WALL = 44.2, 1.6 # strip's back sits on this radius; 2*pi*44.2 = 278 mm = 40 pixels at 144/m
N_PIXELS = 40                 # cut 40 pixels; one every 9 degrees
REFL_R0, REFL_DEPTH, REFL_R_OUT = 46.0, 13.8, 61.5   # v9: R0 pulled in to light the inner ring   # 45-degree reflector: inner bottom radius, depth, outer radius
# LED ring option (24x WS2812B ring; common size 86 mm OD / 72 mm ID - MEASURE YOURS)
LED_OD, LED_ID, LED_PCB_T = 86.0, 72.0, 1.6
AIR_GAP = 11.0                # diffuser underside to LED top (10-12 mm)
# v9: TWO concentric light rings with a solid white web between them (Namita's sketch).
# The web is part of the plate, not a loose part - it prints white with the plate, cannot
# drift out of alignment, and blocks the light cleanly between the two rings.
# Both rings must sit inside the reflector's lit band (REFL_R0 .. REFL_R_OUT) and inside
# R 63, because the plane's magnet track recess starts at R 63.4.
# The reflector cone has a flat roof from R 59.9 outwards, so the usable lit band is
# R 46.0 (REFL_R0) to R 59.9. Both windows live inside it and are nearly equal in width.
WIN_IN   = (47.0, 51.0)       # inner light window  (through the plate)  4.0 mm
WEB      = (52.0, 55.0)       # solid white band    (full plate thickness) 3.0 mm
WIN_OUT  = (56.0, 59.8)       # outer light window  (through the plate)  3.8 mm
REB_IN   = (44.0, 52.0)       # rebate holding the inner acrylic ring
REB_OUT  = (55.0, 62.5)       # rebate holding the outer acrylic ring
ACRYLIC_T = 2.0
LASER_CLEAR = 0.2             # acrylic ring smaller than the rebate by this
# kept so the old single-ring look is one edit away
WIN_R_IN, WIN_R_OUT = 44.0, 60.0
REB_R_IN, REB_R_OUT = 43.5, 63.0
# holes
POT_HOLE = 7.2                # pot bushing (M7) clearance
# v13: the fitted pot is a B10K with a KNURLED SPLIT shaft, not a D-shaft. The
# v12 tonearm socket was a D-profile (6 mm with a flat at 4.6) and physically
# cannot go onto a round knurled shaft. Round bore + an M3 grub screw that bites
# into the knurl instead - this also fits a D-shaft, so it is the safer part.
POT_SHAFT_D = 6.2             # knurled shaft measures ~6.0; 6.2 so an FDM print still accepts it
GRUB_D      = 2.5             # M3 self-tapping grub screw, radial into the bore
GRUB_Z      = 6.0             # height up the hub where the grub screw goes
SWITCH_HOLE = 6.3             # mini toggle bushing clearance
SPLINE_HOLE = 7.0             # servo output through the platter centre
M3_CLEAR, M3_INSERT = 3.4, 4.0
CORNER_INSET = 17.0           # v12: = BASE_INSET + 10, so screws sit 10 mm inside the base wall
TONEARM_LIFT = 11.0
TONEARM_L = 112.0             # v10: reaches across the dial from the new pivot
TICK_R = (69.0, 77.0)         # v10: pulled in, hugging the rings as in the sketch
#           # arm underside height above the hub base (hub sits on the pot nut)
BODY_R = 12.0                 # v4: rounded vertical corners (Vivia / Musipple look)
# servo MG90S (MEASURE): screw-hole spacing, shaft offset from body centre, tab-top to spline-top
SERVO_HOLE_SPACING, SERVO_SHAFT_OFFSET, SERVO_TAB_TO_SPLINE = 27.8, 5.5, 12.0
SERVO_BELOW_TAB = 16.0        # tab underside to bottom of the servo body
# --- magnetic plane follower (v2): servo + arm hidden UNDER the plate, only the plane shows on top ---
FOLLOW_R = 71.0               # v10: tighter track (min 70.1 before the magnet recess hits the rebate)
PLANE_TRACK_LEN = 18.0        # v10: smaller plane, matching the sketch's proportions
PLANE_TRACK_T = 3.0           # plane thickness
MAG_D, MAG_T = 4.0, 2.0       # neodymium disc magnets (4 x 2 mm, N52) - 4 needed (2 in plane, 2 in arm)
MAG_FIT = 0.2                 # pocket clearance; glue magnets in
MAG_Y = (0.62, 0.30)          # magnet positions along the plane (fraction of length from the tail): 2 so it can't spin
TRACK_SKIN = 1.5              # plate thinned to this under the plane's track (stronger magnet pull)
UNDER_CLEAR = 0.8             # gap between arm magnets and plate underside
ARM_TOP_Z = -14.5             # arm runs below the LED ring hangers (their bottom is about -12.8)
ARM_T, ARM_W = 4.0, 6.0
HORN_RECESS = 1.5             # single-arm horn sits in a pocket under the arm hub
# base box
FEET = False                  # v11: printed feet removed - see base_box(). Use stick-on rubber feet.
BASE_H, WALL, FLOOR = 54.0, 2.4, 2.0   # 54 so the servo body clears the floor under the tower
# v12: the base is INSET from the top plate. 240x200 left only 5 mm of bed margin on a
# 250x220 CORE One - no room for a skirt, never mind the brim a 54 mm tall part needs.
# Inset 7 mm -> 226 x 186, so 12 mm margin in X and 17 in Y. The plate overhangs as a lip.
BASE_INSET = 7.0
BOSS_R     = 8.0              # v12: corner bosses now merge into BOTH walls (gussets, not posts)
CHAMFER    = 1.6              # v12: 45 deg chamfer round the bottom edge, stepped at 0.2 mm
CABLE_HOLE = 10.0
GRILLE_Z0, GRILLE_Z1 = 13.0, 37.0   # speaker grille band on the front of the base
SPK_D, SPK_X, SPK_Z = 40.0, 190.0, 25.0   # 40 mm 3 W speaker, front-right, behind the grille
# v10: imprinted 'glass' acrylic info panel on the right (CASA logo, SKYDOM, blurb).
# Sits in a rebate so it finishes flush with the plate, like the light rings.
PANEL_X, PANEL_Y, PANEL_W, PANEL_H = 192.0, 86.0, 34.0, 94.0
PANEL_T = 2.0                 # same 2 mm frosted/clear acrylic as the rings
PANEL_LEDGE = 1.5             # ledge width all round so the panel cannot drop through
# engraving
ENGRAVE = 0.6
OUT = "/home/claude/skydom-cad/out/"
# -----------------------------------------------------------------

def at(mesh, x, y, z=0.0):
    mesh.apply_translation([x, y, z]); return mesh

def rev(pts, n=96):
    """revolve a closed (r, z) outline around the z axis into a solid"""
    from shapely.geometry.polygon import orient
    p = orient(Polygon(pts), 1.0)
    m = revolve(np.array(p.exterior.coords), sections=n)
    if not m.is_volume: m.fix_normals()
    return m

def rounded(w, d, r, off=0.0):
    p = Polygon([(r, 0), (w - r, 0), (w, r), (w, d - r), (w - r, d), (r, d), (0, d - r), (0, r)])
    p = shapely_box(r, r, w - r, d - r).buffer(r, resolution=24)
    return p.buffer(off, resolution=24) if off else p

def union(ms): return trimesh.boolean.union(ms, engine="manifold")
def diff(a, bs): return trimesh.boolean.difference([a] + list(bs), engine="manifold")

def ring(r_in, r_out, h, x, y, z=0.0):
    m = annulus(r_min=r_in, r_max=r_out, height=h, sections=128)
    return at(m, x, y, z + h / 2)

def cyl(r, h, x, y, z=0.0, sections=64):
    return at(cylinder(radius=r, height=h, sections=sections), x, y, z + h / 2)

def blk(sx, sy, sz, x, y, z=0.0):
    return at(box(extents=[sx, sy, sz]), x, y, z + sz / 2)

# ================= TOP PLATE (assembly orientation: top face at z = PLATE_T) =================
def top_plate():
    cx, cy = C
    plate = extrude_polygon(rounded(PLATE_W, PLATE_D, BODY_R), PLATE_T)
    cuts = [
        ring(*WIN_IN,  PLATE_T + 2, cx, cy, -1),                                     # v9 inner light window
        ring(*WIN_OUT, PLATE_T + 2, cx, cy, -1),                                     # v9 outer light window
        ring(*REB_IN,  ACRYLIC_T + 1, cx, cy, PLATE_T - ACRYLIC_T),                  # v9 inner rebate
        ring(*REB_OUT, ACRYLIC_T + 1, cx, cy, PLATE_T - ACRYLIC_T),                  # v9 outer rebate
        # WEB (R 53-56) is cut by nothing, so it stays full plate thickness: the white band
        cyl(POT_HOLE / 2, PLATE_T + 2, *PIVOT, -1),
    ]
    for sx in (CORNER_INSET, PLATE_W - CORNER_INSET):
        for sy in (CORNER_INSET, PLATE_D - CORNER_INSET):
            cuts.append(cyl(M3_CLEAR / 2, PLATE_T + 2, sx, sy, -1))
    # v8: record pocket in the centre island (self-centring, any rotation)
    cuts.append(cyl(REC_POCKET[0], REC_POCKET[1] + 1, cx, cy, PLATE_T - REC_POCKET[1]))
    # v5: bird slots (seat on top, reed-switch channel underneath)
    for (bx, by) in BIRD_SLOTS:
        cuts.append(cyl(SLOT_D / 2, SLOT_DEPTH + 1, bx, by, PLATE_T - SLOT_DEPTH))     # token seat
        cuts.append(cyl(TACT_HOLE / 2, PLATE_T + 2, bx, by, -1))                       # plunger hole
        cuts.append(blk(TACT_BODY, TACT_BODY, TACT_POCKET + 1, bx, by, -1))            # switch body pocket
    # v10: toggle bushing (top-left, orange dome cap goes on it)
    if SWITCH is not None:
        cuts.append(cyl(SWITCH_HOLE / 2, PLATE_T + 2, *SWITCH, -1))
    # v10: rebate for the imprinted acrylic info panel (flush, like the light rings)
    cuts.append(blk(PANEL_W, PANEL_H, PANEL_T + 1, PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H / 2,
                    PLATE_T - PANEL_T))
    cuts.append(blk(PANEL_W - 2 * PANEL_LEDGE, PANEL_H - 2 * PANEL_LEDGE, PLATE_T + 2,
                    PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H / 2, -1))                 # light through it
    # v4: the platter is a separate ripple disc (11_platter_ripple) glued on the centre island
    # compass band ticks every 15 deg, N longer, + small north triangle
    for k in range(24):
        a = math.radians(90 - k * 15)
        r0, r1 = (TICK_R[0] - 1.0, TICK_R[1] + 1.0) if k % 6 == 0 else TICK_R   # outside the plane's track
        mid = (r0 + r1) / 2
        t = blk(r1 - r0, 1.0, ENGRAVE + 1, 0, 0, 0)
        t.apply_transform(trimesh.transformations.rotation_matrix(a, [0, 0, 1]))
        at(t, cx + mid * math.cos(a), cy + mid * math.sin(a), PLATE_T - ENGRAVE)
        cuts.append(t)
    # thin the plate from underneath along the plane's track so the magnets pull through only TRACK_SKIN
    rs_ = _mag_radii()
    cuts.append(ring(min(rs_) - MAG_D / 2 - 1.6, max(rs_) + MAG_D / 2 + 1.6, PLATE_T - TRACK_SKIN + 1, cx, cy, -1))
    # (v7: no room for the triangle; N is the long tick + the plane's home)
    plate = diff(plate, cuts)

    adds = []
    if LED_MODE == "ring":
        # LED ring hangers: 6 legs just outside the window, with lips the PCB rests on (LEDs face up)
        led_top_z = PLATE_T - ACRYLIC_T - AIR_GAP          # LED top surface
        pcb_bot = led_top_z - LED_PCB_T
        lip_t = 1.2
        leg_r = REB_R_OUT - 1.5                            # sits under the rebate floor
        for k in range(6):
            a = math.radians(30 + k * 60)
            lx, ly = cx + leg_r * math.cos(a), cy + leg_r * math.sin(a)
            leg = blk(3.0, 3.0, 0 - (pcb_bot - lip_t), lx, ly, pcb_bot - lip_t)
            lip_len = leg_r - (LED_OD / 2 - 1.5)
            lip = blk(lip_len, 3.0, lip_t, 0, 0, 0)
            lip.apply_transform(trimesh.transformations.rotation_matrix(a, [0, 0, 1]))
            mr = leg_r - lip_len / 2
            at(lip, cx + mr * math.cos(a), cy + mr * math.sin(a), pcb_bot - lip_t)
            adds += [leg, lip]
    else:
        # LED STRIP drum: the strip wraps round a drum hanging under the platter, LEDs facing OUT;
        # a 45-degree reflector cone bounces each LED's light straight up through its own sector of the ring.
        top = 0.4                                         # sinks into the plate so it fuses
        drum = rev([(DRUM_R - DRUM_WALL, top), (DRUM_R - DRUM_WALL, -STRIP_W - 1.0), (DRUM_R + 1.2, -STRIP_W - 1.0),
                        (DRUM_R + 1.2, -STRIP_W - 0.2), (DRUM_R, -STRIP_W - 0.2), (DRUM_R, top)][::-1])   # lip holds the strip's lower edge
        r0, rz0 = REFL_R0, -REFL_DEPTH
        r1 = REFL_R_OUT - 1.6; z1 = rz0 + (r1 - r0)       # 45-degree face ends here, then a vertical wall up to the plate
        cone = rev([(r0, rz0), (REFL_R_OUT, rz0), (REFL_R_OUT, top), (r1, top), (r1, z1)])
        drum.apply_translation([cx, cy, 0]); cone.apply_translation([cx, cy, 0])
        # 3 ribs under the strip tie the platter island (inside the light window) to the plate, so it stays centred
        ribs = []
        for k in range(3):
            rb = blk(REFL_R0 - (DRUM_R - DRUM_WALL) + 1.0, 3.0, 1.4, 0, 0, 0)
            rb.apply_translation([(DRUM_R - DRUM_WALL + REFL_R0 + 1.0) / 2, 0, rz0 + 0.7])
            rb.apply_transform(trimesh.transformations.rotation_matrix(math.radians(90 + k * 120), [0, 0, 1]))
            ribs.append(at(rb, cx, cy, 0))
        adds += [drum, cone] + ribs
    # v8: 4 corner locators for the RC522 reader, glued flat against the plate's underside under the record
    for sx in (-1, 1):
        for sy in (-1, 1):
            px, py = cx + sx * (RC522[0] / 2 + 0.9), cy + sy * (RC522[1] / 2 + 0.9)
            l = union([blk(1.8, 7.0, 3.0, px, py - sy * 2.6, -3.0 + 0.01), blk(7.0, 1.8, 3.0, px - sx * 2.6, py, -3.0 + 0.01)])
            adds.append(l)
    return union([plate] + adds)

# ================= SERVO TOWER (stands on the base floor, under the platter centre) =================
def servo_tower():
    """The arm sweeps a full circle under the plate, so nothing can hang from the plate inside it.
    The servo stands on this tower instead: glue/screw it to the base floor right under the platter centre.
    Pillar tops = underside of the servo's mounting tabs. Body drops through the frame cut-out."""
    floor_z = -(BASE_H - FLOOR)                       # base floor top, in plate coordinates
    spline_top = ARM_TOP_Z - ARM_T + HORN_RECESS - 1.5
    tab_bot = spline_top - SERVO_TAB_TO_SPLINE - 2.5  # MG90S tab is ~2.5 mm thick
    h = tab_bot - floor_z
    assert tab_bot - SERVO_BELOW_TAB > floor_z, 'servo body hits the floor: raise BASE_H'
    frame = blk(SERVO_HOLE_SPACING + 12, 22, 2.0, 0, 0)
    pillars = [cyl(3.0, h, x, 0) for x in (-SERVO_HOLE_SPACING / 2, SERVO_HOLE_SPACING / 2)]
    t = union([frame] + pillars)
    cuts = [blk(23.5, 13.0, 10, 0, 0, -1)]                                   # body cut-out
    cuts += [cyl(0.9, h + 2, x, 0, 3) for x in (-SERVO_HOLE_SPACING / 2, SERVO_HOLE_SPACING / 2)]  # M2 pilots
    cuts += [cyl(1.7, 5, x, 0, -1) for x in (-(SERVO_HOLE_SPACING / 2 + 4.5), SERVO_HOLE_SPACING / 2 + 4.5)]  # M3 to floor
    return diff(t, cuts)
    # NOTE: place the tower so the servo SHAFT (offset SERVO_SHAFT_OFFSET from body centre) is under the platter centre.

def bottom_chamfer(b, chamf=CHAMFER, step=0.2):
    """45 deg chamfer on the bottom edge, cut as 0.2 mm steps - which is exactly what a
    0.2 mm layer height prints anyway. Kills elephant's foot and gives a clean edge."""
    cuts, n = [], int(round(chamf / step))
    for i in range(n):
        shrink = chamf - i * step
        full  = rounded(PLATE_W, PLATE_D, BODY_R, -BASE_INSET)
        small = rounded(PLATE_W, PLATE_D, BODY_R, -BASE_INSET - shrink)
        cuts.append(at(extrude_polygon(full.difference(small), step + 0.02), 0, 0, i * step))
    return diff(b, cuts)

# ================= BASE BOX =================
def base_box():
    outer = extrude_polygon(rounded(PLATE_W, PLATE_D, BODY_R, -BASE_INSET), BASE_H)
    inner = at(extrude_polygon(rounded(PLATE_W, PLATE_D, BODY_R, -BASE_INSET - WALL), BASE_H), 0, 0, FLOOR)
    b = diff(outer, [inner])
    bosses = []
    for sx in (CORNER_INSET, PLATE_W - CORNER_INSET):
        for sy in (CORNER_INSET, PLATE_D - CORNER_INSET):
            bo = cyl(BOSS_R, BASE_H - FLOOR, sx, sy, FLOOR)
            bo = diff(bo, [cyl(M3_INSERT / 2, 9, sx, sy, BASE_H - 8)])
            bosses.append(bo)
    b = union([b] + bosses)
    # cable exit + vents in the back (north) wall
    back_y = PLATE_D - BASE_INSET - WALL / 2
    cut = [at(cylinder(radius=CABLE_HOLE / 2, height=WALL + 4, sections=48,
                       transform=trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0])),
              PLATE_W / 2, back_y, FLOOR + 8)]
    for i in range(6):
        cut.append(blk(3, WALL + 4, 18, PLATE_W / 2 + 25 + i * 7, back_y, FLOOR + 14))
    # v4: speaker grille band across the front (Vivia-style), speaker held in a ring behind it
    for gx in np.arange(BASE_INSET + 16.0, PLATE_W - BASE_INSET - 16.0 + 0.01, 4.0):
        for gz in np.arange(GRILLE_Z0, GRILLE_Z1 + 0.01, 4.0):
            cut.append(at(cylinder(radius=1.1, height=WALL + 4, sections=12,
                                   transform=trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0])), gx, BASE_INSET + WALL / 2, gz))
    b = diff(b, cut)
    spk = annulus(r_min=SPK_D / 2 + 0.3, r_max=SPK_D / 2 + 2.5, height=4.0, sections=96,
                  transform=trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
    spk.apply_translation([SPK_X, BASE_INSET + WALL + 2.0 - 0.01, SPK_Z])
    b = union([b, spk])
    # v11: the four Ø10 x 2 feet are GONE.
    # They made the box unprintable: the first layer was only those 4 pads (~314 mm2 of
    # contact on a 240 x 200 part), and then the whole floor started 2 mm up in mid-air,
    # bridging 210 mm between them. No layer height or bed levelling can rescue that.
    # The box now sits flat on the bed on its full floor. Use 4 stick-on rubber feet.
    if FEET:
        feet = [cyl(5, 2, sx, sy, -2) for sx in (15, PLATE_W - 15) for sy in (15, PLATE_D - 15)]
        b = union([b] + feet)
    return bottom_chamfer(b)

# ================= SMALL PARTS (print flat) =================
def tonearm():
    # v4: tall hub so the arm passes ~9.5 mm above the plate, clear of the 3D plane (7 mm tall) gliding underneath
    hub = cyl(8, TONEARM_LIFT + 4, 0, 0)
    arm = blk(TONEARM_L, 8, 4, TONEARM_L / 2, 0, TONEARM_LIFT)
    head = blk(12, 10, 5, TONEARM_L, 0, TONEARM_LIFT - 1)
    a = union([hub, arm, head])
    bore = cyl(POT_SHAFT_D / 2, 20, 0, 0, -5)                 # plain round, fits knurled OR D shafts
    grub = trimesh.creation.cylinder(radius=GRUB_D / 2, height=20, sections=32)
    grub.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [0, 1, 0]))
    grub.apply_translation([0, 0, GRUB_Z])
    return diff(a, [bore, grub])

def needle():
    blade = extrude_polygon(Polygon([(-5, -3), (30, -0.8), (30, 0.8), (-5, 3)]), 1.6)
    hub = cyl(5.5, 1.6, 0, 0)
    n = union([blade, hub])
    return diff(n, [cyl(1.1, 5, 0, 0, -1),                       # horn screw
                    blk(22, 5.6, 0.9, 6, 0, -0.01)])             # keys onto a single-arm horn

# Traced from Namita's concept drawing (orange plane at N), mirrored so it is symmetric.
# Unit length: nose at y=1, tail at y=0, centred on x=0.
PLANE_OUTLINE = [(-0.4704, 0.5435), (-0.4672, 0.5781), (-0.4522, 0.5971), (-0.4101, 0.6007), (-0.3737, 0.6344), (-0.2256, 0.7015), (-0.1522, 0.7261), (-0.1219, 0.751), (-0.1047, 0.8206), (-0.1088, 0.8558), (-0.0993, 0.89), (-0.0552, 0.9681), (-0.0229, 0.9963), (-0.011, 1.0), (0.0242, 0.9963), (0.0561, 0.9687), (0.0762, 0.939), (0.1096, 0.8569), (0.106, 0.8225), (0.1149, 0.7935), (0.1161, 0.7642), (0.1409, 0.7332), (0.3291, 0.6576), (0.3755, 0.6342), (0.4114, 0.6007), (0.4534, 0.5971), (0.4677, 0.5792), (0.471, 0.5676), (0.4609, 0.4938), (0.4481, 0.4768), (0.4345, 0.4678), (0.4252, 0.4506), (0.4125, 0.445), (0.3653, 0.4587), (0.1624, 0.5504), (0.1254, 0.5546), (0.104, 0.5369), (0.1006, 0.5277), (0.0976, 0.3579), (0.1309, 0.3276), (0.1544, 0.3187), (0.2152, 0.2582), (0.2871, 0.2203), (0.2947, 0.1928), (0.3134, 0.1678), (0.3114, 0.1427), (0.3005, 0.1023), (0.2771, 0.0916), (0.2659, 0.0768), (0.2531, 0.0722), (0.1623, 0.1256), (0.1217, 0.1349), (0.1047, 0.1452), (0.0645, 0.1443), (0.0476, 0.1264), (0.0465, 0.0737), (0.0286, 0.0199), (0.0118, 0.0034), (0.0006, 0.0), (-0.0105, 0.0034), (-0.0274, 0.0199), (-0.0453, 0.0737), (-0.0464, 0.1265), (-0.0633, 0.1443), (-0.1035, 0.1452), (-0.1205, 0.1349), (-0.161, 0.1256), (-0.2518, 0.0722), (-0.2646, 0.0768), (-0.2771, 0.0925), (-0.2985, 0.1012), (-0.3102, 0.1428), (-0.3121, 0.1679), (-0.2935, 0.1928), (-0.2859, 0.2203), (-0.2136, 0.2585), (-0.1535, 0.3185), (-0.1297, 0.3276), (-0.0964, 0.3578), (-0.0994, 0.5277), (-0.1028, 0.5369), (-0.1242, 0.5546), (-0.1611, 0.5504), (-0.3638, 0.4588), (-0.4106, 0.445), (-0.423, 0.4498), (-0.4333, 0.4678), (-0.4561, 0.4868), (-0.4704, 0.5435)]

PLANE_LEN = 24.0             # stand-alone icon length (mm)
PLANE_T = 2.4                # icon thickness
POINTER_R = 40.0             # radius where the plane rides (middle of the light window)
POINTER_PLANE_LEN = 16.0     # plane size on the pointer arm

def plane_shape(length):
    from shapely.affinity import scale
    p = Polygon(PLANE_OUTLINE)
    return scale(p, length, length, origin=(0, 0))

def plane_icon():
    """Flat cute plane from her drawing, to glue on top of the plate at N or anywhere."""
    return extrude_polygon(plane_shape(PLANE_LEN), PLANE_T)

def plane_pointer():
    """Needle variant: servo-horn hub at the platter centre, thin arm, her plane riding
    over the glowing ring with its nose pointing outwards."""
    from shapely.affinity import translate
    hub = cyl(5.5, 1.6, 0, 0)
    arm = extrude_polygon(Polygon([(-1.5, 0), (1.5, 0), (1.2, POINTER_R - 4), (-1.2, POINTER_R - 4)]), 1.6)
    pl = translate(plane_shape(POINTER_PLANE_LEN), 0, POINTER_R - POINTER_PLANE_LEN / 2)
    plane = extrude_polygon(pl, 2.0)
    n = union([hub, arm, plane])
    return diff(n, [cyl(1.1, 5, 0, 0, -1),                         # horn screw
                    blk(5.6, 22, 0.9, 0, -6, -0.01)])              # slot for a single-arm horn (points away from the plane)

def _mag_radii():
    L = PLANE_TRACK_LEN
    return [FOLLOW_R - L / 2 + f * L for f in MAG_Y]

def plane_flat():
    """v2 flat plane traced from the drawing (kept as an option)."""
    L = PLANE_TRACK_LEN
    p = extrude_polygon(plane_shape(L), PLANE_TRACK_T)
    pockets = [cyl(MAG_D / 2 + MAG_FIT, MAG_T + 0.2 + 1, 0, f * L, -1) for f in MAG_Y]
    return diff(p, pockets)

def _yz_extrude(poly, t):
    """extrude a polygon drawn in (y, z) to thickness t centred on x = 0"""
    m = extrude_polygon(poly, t)                           # (a, b, c) = (y, z, x)
    m.apply_transform(np.array([[0, 0, 1, 0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1.0]]))
    m.apply_translation([-t / 2, 0, 0]); return m

def plane_follower():
    """v4: a little 3D jet (fuselage, swept wings, tailplane, fin, canopy) with a flat belly that glides on the
    plate and two magnet pockets in the belly. Tail at y = 0, nose at y = L (nose points outwards on the track).
    Prints belly-down, no supports."""
    L = 25.0                                    # designed at 25 mm, then scaled to PLANE_TRACK_LEN
    fus = trimesh.creation.icosphere(subdivisions=4); fus.apply_scale([4.2, L / 2, 4.2]); fus.apply_translation([0, L / 2, 2.0])
    can = trimesh.creation.icosphere(subdivisions=3); can.apply_scale([2.0, 3.6, 2.0]); can.apply_translation([0, 0.70 * L, 4.6])
    wing = Polygon([(-2, 0.40 * L), (-13.0, 0.33 * L), (-13.0, 0.43 * L), (-2, 0.67 * L),
                    (2, 0.67 * L), (13.0, 0.43 * L), (13.0, 0.33 * L), (2, 0.40 * L)]).buffer(0.6).buffer(-0.6)
    wings = extrude_polygon(wing, 1.5)
    tail = Polygon([(-1.5, 0.03 * L), (-6.5, 0.0), (-6.5, 0.08 * L), (-1.5, 0.20 * L),
                    (1.5, 0.20 * L), (6.5, 0.08 * L), (6.5, 0.0), (1.5, 0.03 * L)]).buffer(0.4).buffer(-0.4)
    tails = extrude_polygon(tail, 1.3)
    fin = _yz_extrude(Polygon([(0.02 * L, 2.0), (0.26 * L, 3.8), (0.09 * L, 7.0), (0.01 * L, 7.0)]).buffer(0.3).buffer(-0.3), 1.2)
    p = union([fus, can, wings, tails, fin])
    p = diff(p, [blk(60, 3 * L, 20, 0, L / 2, -20)])                    # flat belly at z = 0
    p.apply_scale(PLANE_TRACK_LEN / L); L = PLANE_TRACK_LEN
    pockets = [cyl(MAG_D / 2 + MAG_FIT, MAG_T + 0.2 + 1, 0, f * L, -1) for f in MAG_Y]
    return diff(p, pockets)

def bird_token():
    """v6: sleek minimalist bird (smooth blended body, head, upswept tail, small beak), 90 % scale, flat belly
    with a 6 x 2 mm magnet pocket. Built in bird_sleek.py. Print 5, belly down, 0.12 mm layers, no supports."""
    import bird_sleek
    return bird_sleek.bird(scale=1.0, mag_d=TOKEN_MAG_D, mag_t=TOKEN_MAG_T)

def record(kind="qeop"):
    """v8: a swappable record. 'qeop' = fine concentric ripples, 'docks' = wide slow swells (water).
    NFC sticker pocket underneath (centre). Drops into the plate's centre pocket. Prints flat side down, 0.12 mm."""
    R = REC_R
    wl, amp = (5.5, 1.4) if kind == "qeop" else (9.0, 1.8)
    pts = [(0.0, 0.0), (R, 0.0)]
    for r in np.arange(R, -0.001, -0.25):
        fade = min(1.0, r / 6.0) * min(1.0, (R - r) / 3.0)
        z = 1.6 + amp * (0.5 - 0.5 * math.cos(2 * math.pi * (r - 3.0) / wl)) * fade
        if r < 2.6: z = 4.4                                          # spindle nub
        pts.append((r, z))
    m = rev(pts, n=128)
    return diff(m, [cyl(TAG_D / 2, TAG_T + 1, 0, 0, -1)])

def platter_ripple():
    return record("qeop")

def follower_arm():
    """Hidden arm under the plate. Hub keys onto a single-arm servo horn at the platter centre,
    runs under the LED ring, then rises to just under the plate at FOLLOW_R and carries 2 magnets.
    Printed as modelled (flat side down). Arm points along +Y = the plane's nose direction."""
    rs = _mag_radii()
    top = (PLATE_T - TRACK_SKIN) - UNDER_CLEAR          # riser top sits inside the plate's underside track recess
    hub = cyl(7.0, ARM_T, 0, 0)
    bar = blk(ARM_W, FOLLOW_R, ARM_T, 0, FOLLOW_R / 2)
    pad_lo, pad_hi = min(rs) - MAG_D / 2 - 1.0, max(rs) + MAG_D / 2 + 1.0
    rise_h = top - ARM_TOP_Z + ARM_T
    riser = blk(MAG_D + 3.2, pad_hi - pad_lo, rise_h, 0, (pad_lo + pad_hi) / 2)
    a = union([hub, bar, riser])
    cuts = [cyl(1.1, 30, 0, 0, -1),                                       # horn screw
            blk(5.8, 22, HORN_RECESS + 1, 0, 4, -1),                      # horn pocket (horn arm under the bar)
            cyl(3.6, HORN_RECESS + 1, 0, 0, -1)]                          # horn boss
    cuts += [cyl(MAG_D / 2 + MAG_FIT, MAG_T + 1, 0, r, rise_h - MAG_T) for r in rs]
    return diff(a, cuts)

# ================= LASER: frosted acrylic diffuser ring =================
def diffuser_svg():
    """v9: both acrylic rings on one sheet, side by side. RED = cut, BLUE = engraved grooves."""
    in_ri,  in_ro  = REB_IN[0]  + LASER_CLEAR, REB_IN[1]  - LASER_CLEAR
    out_ri, out_ro = REB_OUT[0] + LASER_CLEAR, REB_OUT[1] - LASER_CLEAR
    pad = 6.0
    w = out_ro * 2 + in_ro * 2 + pad * 3
    h = max(out_ro, in_ro) * 2 + pad * 2
    c1 = (pad + out_ro, h / 2)                       # outer ring, left
    c2 = (pad * 2 + out_ro * 2 + in_ro, h / 2)       # inner ring, right
    cuts, eng = [], []
    for (cx_, cy_), ri, ro, label in ((c1, out_ri, out_ro, "OUTER"), (c2, in_ri, in_ro, "INNER")):
        cuts.append(f'<circle cx="{cx_:.2f}" cy="{cy_:.2f}" r="{ro:.2f}"/>')
        cuts.append(f'<circle cx="{cx_:.2f}" cy="{cy_:.2f}" r="{ri:.2f}"/>')
        for r in np.arange(ri + 1.5, ro - 1.0, 1.6):
            eng.append(f'<circle cx="{cx_:.2f}" cy="{cy_:.2f}" r="{r:.2f}"/>')
        eng.append(f'<text x="{cx_:.2f}" y="{cy_:.2f}" font-size="3" text-anchor="middle" '
                   f'fill="#0000FF">{label} {ri*2:.1f}-{ro*2:.1f}</text>')
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w:.1f}mm" height="{h:.1f}mm" viewBox="0 0 {w:.1f} {h:.1f}">
<g id="ENGRAVE_grooves" fill="none" stroke="#0000FF" stroke-width="0.3">{"".join(eng)}</g>
<g id="CUT" fill="none" stroke="#FF0000" stroke-width="0.1">{"".join(cuts)}</g></svg>'''

if __name__ == "__main__":
    import os
    os.makedirs(OUT, exist_ok=True)
    tp = top_plate(); bb = base_box()
    # assembly check file (plate sits on the base)
    asm = tp.copy(); asm.apply_translation([0, 0, BASE_H])
    trimesh.util.concatenate([bb, asm]).export(OUT + "assembly_preview.stl")
    # print orientation: top plate face-down
    tpp = tp.copy(); tpp.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
    tpp.apply_translation(-tpp.bounds[0]); tpp.export(OUT + "01_top_plate_PRINT_FACE_DOWN.stl")
    bb.apply_translation(-bb.bounds[0]); bb.export(OUT + "02_base_box.stl")
    for name, m in [("03_tonearm", tonearm()), ("04_needle", needle()), ("05_plane_icon", plane_icon()), ("07_plane_follower_TOP", plane_follower()), ("11a_record_QEOP", record("qeop")), ("11b_record_ROYAL_DOCKS", record("docks")), ("12_bird_token_x5", bird_token()), ("08_follower_arm_HIDDEN", follower_arm()), ("09_servo_tower", servo_tower())]:
        m.apply_translation(-m.bounds[0]); m.export(OUT + name + ".stl")
    open(OUT + "06_diffuser_ring_LASER.svg", "w").write(diffuser_svg())
    for f in sorted(os.listdir(OUT)):
        if f.endswith(".stl"):
            m = trimesh.load(OUT + f)
            print(f"{f:40s} {m.extents.round(1)} mm  watertight={m.is_watertight}")


# ================= v13: light baffle + bird button fix =================
def light_baffle():
    """Vertical wall standing in the WEB band (r 52-55) between the two light
    windows. Without it the outer ring's colour washes across into the inner
    window and the two rings stop reading as separate things. Sits from the
    plate underside down past the LED tops (LED top is at z = -10).
    ONE notch at the bottom, at +Y, lets the strip cross between the rings -
    rotate the printed part so the notch lands where your strip actually
    crosses. Glue the top edge to the plate underside."""
    H = 14.0
    wall  = ring(52.2, 54.8, H, 0, 0, -H)
    notch = blk(20.0, 8.0, 6.0, 0, 53.5, -H - 0.5)
    return diff(wall, [notch])


def bird_plunger_pin():
    """The token's base rests on the plate top and the switch plunger sits a
    couple of mm BELOW the plate underside, so the token never reaches it -
    which is exactly why pressing a bird does nothing. This pin bridges the
    gap. Head stands 1 mm proud of the plate, shaft drops through the 5.5 mm
    hole onto the switch, the switch's own spring pushes it back up. Print 3."""
    shaft = cyl(2.45, 6.0, 0, 0, 0.0)      # 4.9 dia in the 5.5 hole
    head  = cyl(4.0,  2.0, 0, 0, 6.0)      # 8 dia cap, cannot fall through
    return union([shaft, head])


def bird_switch_carrier():
    """Holds three 6 x 6 mm tact switches at the 18 mm pitch of the engraved
    slots. Mount it to the PLATE underside, not the box wall - the plate is
    what defines where the holes are, so anything referenced to the wall has to
    be aligned by eye in two axes. Set it so the plungers sit about 2 mm below
    the plate underside (roughly 7-8 mm standoffs under this part's base).
    Legs drop through the slots to solder from below."""
    PITCH, L, W, FLR, WH = 18.0, 60.0, 14.0, 2.0, 5.0
    adds, cuts = [blk(W, L, FLR, 0, 0, 0)], []
    for i in (-1, 0, 1):
        y = i * PITCH
        adds.append(blk(10.4, 10.4, WH, 0, y, FLR))
        cuts.append(blk(6.4, 6.4, WH + 1, 0, y, FLR))
        cuts.append(blk(2.6, 8.0, FLR + 2, -3.3, y, -1))
        cuts.append(blk(2.6, 8.0, FLR + 2,  3.3, y, -1))
    for s in (-1, 1):
        adds.append(cyl(4.5, FLR, 0, s * (L / 2 + 3), 0))
        cuts.append(cyl(1.7, FLR + 2, 0, s * (L / 2 + 3), -1))
    return diff(union(adds), cuts)


def follower_arm_direct():
    """v13.1 — hub bores STRAIGHT onto the servo spline. No horn needed.

    The v13 arm had a slot and a round recess for a single-arm horn. If the
    horn bag is lost, that part cannot mount on anything: a 20-tooth spline
    will not go into a 2.2 mm screw hole. This version replaces the horn
    pocket with a 4.9 mm socket that presses onto the spline itself - the
    spline cuts its own teeth into the PLA, which grips harder than a horn.
    The servo's own centre screw still goes down the middle to retain it.
    A 1.2 mm vent under each magnet pocket lets air out so the magnet seats
    flush instead of riding proud on trapped air.
    Print FLAT, as modelled, magnet pockets upward. No supports."""
    rs   = _mag_radii()
    top  = (PLATE_T - TRACK_SKIN) - UNDER_CLEAR
    HUB_H, SPL_D, SPL_DEEP = 9.0, 4.9, 5.4
    hub  = cyl(7.5, HUB_H, 0, 0)
    bar  = blk(ARM_W, FOLLOW_R, ARM_T, 0, FOLLOW_R / 2)
    pad_lo, pad_hi = min(rs) - MAG_D / 2 - 1.0, max(rs) + MAG_D / 2 + 1.0
    rise_h = top - ARM_TOP_Z + ARM_T
    riser  = blk(MAG_D + 3.2, pad_hi - pad_lo, rise_h, 0, (pad_lo + pad_hi) / 2)
    a = union([hub, bar, riser])
    cuts = [cyl(SPL_D / 2, SPL_DEEP, 0, 0, -0.01),      # spline socket, from below
            cyl(1.1, 40, 0, 0, -1)]                      # servo centre screw, right through
    for r in rs:
        cuts.append(cyl(MAG_D / 2 + MAG_FIT, MAG_T + 1, 0, r, rise_h - MAG_T))
        cuts.append(cyl(0.6, rise_h, 0, r, -0.01))       # glue / air vent
    return diff(a, cuts)


def bird_button_cap():
    """v13.2 — press-cap for a laser-cut bird seat.

    The printed plate had a 14 mm counterbore for the token and a 7.2 mm
    pocket under it holding the switch body. The laser-cut plate has neither -
    a laser only makes through-holes - so the switch ends up bridged across a
    14 mm hole on putty, with nothing for the token to sit on.

    This cap drops into that hole. The 17 mm flange rests on the plate so it
    cannot fall through, the spigot centres it, and the pillar underneath
    lands on the switch plunger. Press the cap - or the bird standing on it -
    and the switch clicks. The dished top locates the token's base.

    TRIM THE PILLAR so the flange sits about 1 mm proud of the plate with the
    switch unpressed. Too long and the switch is held permanently down; too
    short and nothing happens. Cut a little, test, cut again.
    Print flange-down, dish on the bed. No supports. Print 3."""
    FL_D, FL_T   = 17.0, 2.5     # flange: wider than the 14 mm hole
    SP_D, SP_T   = 13.4, 1.6     # spigot: centres it in the hole
    PI_D, PI_L   =  4.0, 7.0     # pillar: reaches the plunger — TRIM THIS
    DI_D, DI_T   = 12.0, 0.8     # dish: seats the bird token
    a = union([cyl(FL_D / 2, FL_T, 0, 0, 0),
               cyl(SP_D / 2, SP_T, 0, 0, -SP_T),
               cyl(PI_D / 2, PI_L, 0, 0, -SP_T - PI_L)])
    return diff(a, [cyl(DI_D / 2, DI_T + 1, 0, 0, FL_T - DI_T)])
