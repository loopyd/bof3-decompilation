#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* One 8-byte projected screen entry: func_801AFF04 writes the halfword pair at
 * +0x00/+0x02 into an entry and leaves the trailing four bytes unwritten. The
 * 8-byte stride is proven by the two entries at frame offsets 0x38 and 0x40. */
typedef struct World02Area11113ScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} World02Area11113ScreenPoint;

/* Resident helpers this overlay renderer calls, declared the way the exact
 * projection siblings declare them: func_801AFE18 fills the projection scratch
 * handed as arg0, func_801AFF04 projects the three-word point handed as arg0
 * into the screen pair at arg1, mathSineFixed and mathCosineFixed return the
 * sine and cosine samples of a phase, and linkGridPrimitive links a primitive at
 * the passed work coordinate pair with its kind and size class. */
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F2DA0
 * @behavior Parts quad ring renderer of the byte-1 parts animation. It first
 *           installs texture page (0, 1, 0x380, 0x100) on g_PrimCursor through
 *           GetTPage and SetDrawMode with dtd 1, queues the 0xC-byte draw mode
 *           with GpuAppendPrim at slot 2 and fills the frame projection scratch
 *           through func_801AFE18. It then projects the two radius points of
 *           the parts block handed as arg0: the first uses the signed x
 *           argument for its y and z offsets added to words 4 and 8 of that
 *           block with the sine and cosine of phase zero, the second uses the
 *           signed y argument the same way, and each projection writes one
 *           eight-byte screen entry at frame offsets 0x38 and 0x40. A 32-pass
 *           phase loop then copies the current point, re-arms the same draw
 *           mode and links the 0xC-byte draw-mode cell at that copied x/y pair,
 *           stamps a semi-transparent POLY_G4 at g_PrimCursor, fills its first
 *           two vertices from the previous screen entries, advances the phase
 *           by 0x80, rebuilds the two radius points at the new phase and
 *           projects them again, fills the last two vertices from the fresh
 *           entries, shades the inner pair 0x80 grey and the outer pair black,
 *           and links the 0x24-byte quad at the same copied point. The loop
 *           runs 32 passes and returns nothing; the 0xB0-byte frame holds the
 *           two 16-byte points, the two 8-byte screen entries and the 0x40-byte
 *           projection scratch below the saved registers.
 *
 * Name evidence: the caller 0x801F2CFC animates the parts block at work-record
 *           offset 0x34 with the signed halfword pair at 0x2E and 0x30 and
 *           names 0x801F2DA0 as the overlay renderer for that block; the body
 *           emits 32 semi-transparent gouraud quads in one 0x1000-unit turn
 *           around that block position, so the role is a parts quad ring.
 *
 * Shape: no byte-identical or near-identical twin exists. A scan of all 398
 *           extracted payloads under out/binaries found only this payload at
 *           offset 0x1A0 for the full 0x34C-byte span, and a second scan with
 *           every jal word masked found only the same self-hit. The range opens
 *           with its own addiu sp and closes with jr ra, so the data and carve
 *           levers are ineligible, and the target-wide data-candidates report
 *           ranked no candidate. The body is seeded from the original bytes;
 *           the projection scratch, screen-entry stride, draw-mode prologue and
 *           gouraud quad store order follow the exact renderCursorQuadRing,
 *           renderGouraudDomeBand and renderFadingGouraudRing siblings.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPartsQuadRing(u8* parts, s16 x, s16 y) {
  VECTOR point;
  VECTOR saved;
  World02Area11113ScreenPoint screen[2];
  u8 scratch[0x40];
  POLY_G4* prim;
  u16 angle;
  s32 phase;
  u8 i;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1,
              GetTPage(0, 1, 0x380, 0x100), 0);
  GpuAppendPrim(2, 0xC);
  func_801AFE18(scratch);
  point.vx = *(s32*)(parts + 0);
  point.vy = *(s32*)(parts + 4) + ((x * mathCosineFixed(0)) >> 4);
  point.vz = *(s32*)(parts + 8) + ((x * mathSineFixed(0)) << 4);
  func_801AFF04(&point, &screen[0]);
  point.vy = *(s32*)(parts + 4) + ((y * mathCosineFixed(0)) >> 4);
  point.vz = *(s32*)(parts + 8) + ((y * mathSineFixed(0)) << 4);
  func_801AFF04(&point, &screen[1]);
  phase = 0;
  i = 0;
  do {
    saved = point;
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1,
                GetTPage(0, 1, 0x380, 0x100), 0);
    linkGridPrimitive(saved.vx, saved.vy, 0, 0xC);
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = screen[1].x;
    prim->y1 = screen[1].y;
    phase += 0x80, i++;
    angle = (u16)phase;
    point.vx = *(s32*)(parts + 0);
    point.vy = *(s32*)(parts + 4) + ((x * mathCosineFixed(angle)) >> 4);
    point.vz = *(s32*)(parts + 8) + ((x * mathSineFixed(angle)) << 4);
    func_801AFF04(&point, &screen[0]);
    point.vy = *(s32*)(parts + 4) + ((y * mathCosineFixed(angle)) >> 4);
    point.vz = *(s32*)(parts + 8) + ((y * mathSineFixed(angle)) << 4);
    func_801AFF04(&point, &screen[1]);
    do {
      } while (0);
    prim->x2 = screen[0].x;
    prim->y2 = screen[0].y;
    prim->x3 = screen[1].x;
    prim->y3 = screen[1].y;
    prim->r0 = 0x80;
    prim->g0 = 0x80;
    prim->b0 = 0x80;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = 0x80;
    prim->g2 = 0x80;
    prim->b2 = 0x80;
    prim->r3 = 0;
    prim->g3 = 0;
    prim->b3 = 0;
    linkGridPrimitive(saved.vx, saved.vy, 0, 0x24);
  } while (i < 0x20);
}
