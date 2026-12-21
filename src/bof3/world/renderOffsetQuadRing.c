#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Resident helpers declared the way this overlay's exact render siblings
 * declare them: func_801AFE18 fills the 0x50-byte projection scratch handed as
 * arg0, the projector func_801AFF04 converts the three-word point handed as
 * arg0 into the screen halfword pair written at arg1, mathSineFixed and
 * mathCosineFixed return the sine and cosine of a 12-bit phase in the scale of
 * the tables they index, and linkGridPrimitive links one primitive at the passed
 * packed coordinate pair with its kind and size class. */
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared per-frame flip flag of the resident executable; the low bit biases the
 * shared grey level by four. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* One 8-byte projected screen entry: func_801AFF04 writes the halfword pair at
 * +0x00/+0x02 and the trailing four bytes stay unwritten, so the leading pair
 * is copied as one four-byte block. */
typedef struct OffsetQuadRingScreenPair {
  u16 x;
  u16 y;
} OffsetQuadRingScreenPair;

typedef struct OffsetQuadRingScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} OffsetQuadRingScreenPoint;

/* @source 0x801F31E8
 * @behavior Overlay quad ring renderer called by the work-record handlers at
 *   0x801F3108 and 0x801F31A0. It fills the frame's 0x50-byte projection
 *   scratch through func_801AFE18, then seeds the last two entries of a
 *   four-entry screen array from the three-word cursor position handed as
 *   arg0: the first entry projects that position at its own depth word and the
 *   second at that depth plus the caller-supplied offset argument, each after
 *   offsetting x and y by the cosine and sine of phase zero scaled by 0x200 and
 *   shifted right four. Each of the sixteen loop steps advances the phase by
 *   0x100, copies the previous projected pair into the first two screen
 *   entries, rebuilds the point at the cosine and sine of the masked phase and
 *   projects both depths again. The step then publishes texture page (0, 1,
 *   0x3C0, 0) with dither on through GetTPage and SetDrawMode, links the
 *   0x0C-byte draw-mode cell through linkGridPrimitive, fills one semi-transparent
 *   POLY_G4 at g_PrimCursor whose vertices are the previous and fresh
 *   projected pairs, shades its first six colour bytes with a level that
 *   starts at 0x20 biased by four times the low bit of D_80143E6C, ramps down
 *   by four while the masked quad index lies in 4..0x0B and up by four outside
 *   that window for the last six colour bytes, links the 0x24-byte quad
 *   through linkGridPrimitive, and republishes the draw mode with dither off before
 *   the next step. It returns nothing; the 0xC0-byte frame keeps the
 *   four-entry screen array at 0x18, the sixteen-byte VECTOR point at 0x38,
 *   the 0x50-byte projection scratch at 0x48 and the saved registers through
 *   0xBC.
 *
 * Name evidence: the two callers copy the work record's cursor words at
 * +0x34, +0x38 and +0x3C into the three-word array they hand over, and this
 * body emits a ring of sixteen translucent quads around that point with the
 * offset argument added to the third coordinate, so the name states the ring
 * and its offset argument.
 *
 * Shape evidence: the exact sibling renderCursorQuadRing at 0x801F3980 in
 * emi/world03/area145/14 carries the same frame, scratch, screen array, loop,
 * constant texture page and colour ramp, differing only in its literal far
 * depth 0x08000000 where this span adds its second argument and in the extra
 * $fp save that holds that argument. Its statement order, operand forms,
 * declaration style and the 8-byte screen pair copy are transcribed here with
 * this span's own offset argument and address read from its original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderOffsetQuadRing(s32* cursor, s32 offset) {
  OffsetQuadRingScreenPoint screen[4];
  VECTOR point;
  u8 scratch[0x50];
  POLY_G4* prim;
  s32 phase;
  u16 angle;
  s32 color;
  s32 i;

  func_801AFE18(scratch);
  phase = 0;
  point.vx = cursor[0] + ((mathCosineFixed(phase) * 0x200) >> 4);
  point.vy = cursor[1] + ((mathSineFixed(phase) * 0x200) >> 4);
  point.vz = cursor[2];
  func_801AFF04(&point, &screen[2]);
  point.vz = cursor[2] + offset;
  func_801AFF04(&point, &screen[3]);
  color = 0x20 | ((D_80143E6C & 1) << 2);
  i = 0;

  do {
    *(OffsetQuadRingScreenPair*)&screen[0] =
        *(OffsetQuadRingScreenPair*)&screen[2];
    *(OffsetQuadRingScreenPair*)&screen[1] =
        *(OffsetQuadRingScreenPair*)&screen[3];
    phase += 0x100;
    angle = phase;
    point.vx = cursor[0] + ((mathCosineFixed(angle) * 0x200) >> 4);
    point.vy = cursor[1] + ((mathSineFixed(angle) * 0x200) >> 4);
    point.vz = cursor[2];
    func_801AFF04(&point, &screen[2]);
    point.vz = cursor[2] + offset;
    func_801AFF04(&point, &screen[3]);

    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
    linkGridPrimitive(point.vx, point.vy, 0, 0xC);

    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = screen[1].x;
    prim->y1 = screen[1].y;
    prim->x2 = screen[2].x;
    prim->y2 = screen[2].y;
    prim->x3 = screen[3].x;
    prim->y3 = screen[3].y;
    prim->r0 = color;
    prim->g0 = color;
    prim->b0 = color;
    prim->r1 = color;
    prim->g1 = color;
    prim->b1 = color;
    if ((u8)(i - 4) >= 8) {
      color += 4;
    } else {
      color -= 4;
    }
    prim->r2 = color;
    prim->g2 = color;
    prim->b2 = color;
    prim->r3 = color;
    prim->g3 = color;
    prim->b3 = color;
    linkGridPrimitive(point.vx, point.vy, 0, 0x24);

    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x3C0, 0), 0);
    linkGridPrimitive(point.vx, point.vy, 0, 0xC);
    i++;
  } while ((u8)i < 0x10);
}
