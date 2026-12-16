# Skydom - laser files (10 Dec)

Five parts, five PDFs. **RED hairline = CUT. BLUE hairline = SCORE. BLACK = RASTER ENGRAVE.**
Everything is drawn 1:1 in mm. Do not scale on import.

| file | material | size |
| --- | --- | --- |
| `01_top_plate_WHITE_3mm.pdf` | 3 mm WHITE acrylic | 240 x 200 |
| `02_ring_OUTER_frosted_3mm.pdf` | 3 mm FROSTED / opal acrylic | Ø125 |
| `03_ring_SPACER_white_3mm.pdf` | 3 mm WHITE acrylic | Ø110 |
| `04_ring_INNER_frosted_3mm.pdf` | 3 mm FROSTED / opal acrylic | Ø104 |
| `05_casa_block_CLEAR_3mm.pdf` | 3 mm CLEAR acrylic | 34 x 94 |

Use **3 mm for every part** so the ring assembly finishes flush with the plate.

## How the three rings go together
Concentric, keyed by tabs, exactly as in your sketch:

- **inner ring** R 44.0 - 52.0, with four tabs reaching out to R 53.4 at 0 / 90 / 180 / 270 deg
- **spacer** R 52.0 - 55.0, notched on both edges to take them
- **outer ring** R 55.0 - 62.5, with four tabs reaching in to R 53.6 at 45 / 135 / 225 / 315 deg

Tabs and notches are offset from each other by 45 deg so they never collide. Notches are
0.18 mm oversize, which with laser kerf gives a slip fit - push together by hand, no glue.

**Use the tabs, not glue.** The spacer is a free ring floating between two other free rings;
with nothing keying them it drops out of the window the first time the device is lifted.

The assembled disc drops into the plate's window and is supported from below by the drum rim
(inner edge) and the reflector cone's roof (outer edge). Nothing else needed to hold it.

## The window is three arc slots, not a ring
A plain annular window would leave the whole centre island - spindle, grooves, everything -
as a loose disc that falls straight out. The window is cut as **three arc slots with three
4 mm bridges** at 60 / 180 / 300 deg, at the same angles as the ribs in the 3D model, so the
shadows land in the same places rather than adding new ones.

## CASA block
Logo and text raster-engrave. Run them on the **back face** so the engraving is protected and
reads correctly through the acrylic - mirror the file before sending it if your software
doesn't do that for you. Engraved clear acrylic goes frosty white, so the logo appears as
white marks, which is how the real logo reads.

The colour (purple) logo can't be laser-engraved - it is one colour on the machine. The
black-and-white version is the one in this file.

## Plate holes
- 3 bird seats **Ø14, round**, at (196, 36) (196, 54) (196, 72), names scored beside them
- CASA block cut-out 34 x 94 at (192, 86), 2 mm corner radius
- toggle Ø6.3 at (26, 180)
- tonearm / pot bushing Ø7.5 at (166, 170)
- 4 x M3 clearance Ø3.4 at 17 mm in from each corner
- spindle Ø6 at the centre
- compass ticks scored R 69 - 77, record grooves scored R 8 - 40

Plate holes match `skydom_cad.py` v12, so the laser plate and the printed base box line up.

## Before you cut
Run a small test on an offcut first: cut one tab and one notch and check the fit. If it is
tight, grow the notch by another 0.05 mm; if it rattles, shrink it. Kerf varies between
machines and materials, and this is the one dimension worth proving before committing a
240 x 200 sheet.
