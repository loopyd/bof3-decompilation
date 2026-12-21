#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Published scratch work object: the original materialises this cell with a
 * lui 0x1F80 plus a load at displacement 0x44 and reads only its position
 * words at +0x34 and +0x38, so the cell is read through this target's map name
 * rather than a constant-address accessor. */
extern u8* scratchWorkPointerAt1; /* @source 0x1F800044 @kind data */

/* One 8-byte projected screen entry: the projector writes the halfword pair at
 * +0x00/+0x02 and the trailing four bytes stay unwritten. */
typedef struct QuadStripPoint {
  u16 x;
  u16 y;
  u16 pad_04;
  u16 pad_06;
} QuadStripPoint;

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */
void func_8017A9A4(void* arg0);

/* @source 0x801F5050
 * @behavior Flat quad strip emitter driven by the work-record position. It
 *           installs GetTPage(0, 1, 0x3C0, 0) on the packet published at
 *           g_PrimCursor through SetDrawMode with dfe 0 and dtd 1, appends the
 *           0xC-byte draw-mode packet under ordering-table slot 2, and runs
 *           the 0x20-byte projection setup 0x801AFE18 on a 0x40-byte stack
 *           scratch. It then seeds its position vector from the work record:
 *           the word at +0x34 less 0x20000, the word at +0x38, and the depth
 *           0x02000000, projects that point into the near entry of its screen
 *           pair, changes the depth to 0x05000000 and projects it again into
 *           the far entry. Four times it then steps the position by 0x10000,
 *           reinstalls the draw mode with dtd 0, links the two projected
 *           coordinates as kind 0 at size 0x0C through 0x80155A08, stamps the
 *           POLY_F4 at g_PrimCursor through 0x8017A9A4, flags it
 *           semi-transparent, copies the previous near and far pairs into the
 *           vertices 0 and 1, reprojects both depths into the pairs, copies
 *           those into the vertices 2 and 3, writes the shade byte passed in
 *           the first argument into the red, green and blue bytes, and links
 *           the 0x18-byte packet as kind 0 at size 0x18. It takes one byte
 *           argument and returns nothing.
 *
 *           Naming evidence: the shade byte reaches only the three colour
 *           bytes of a flat POLY_F4, and the four iterations each draw one
 *           quad between the previous and the freshly projected edge, which is
 *           a flat quad strip. Its two call sites in the payload,
 *           0x801F3FC4 and 0x801F405C, pass the clipped ramp byte of the
 *           threshold cue or 0xFF.
 *
 *           Lever evidence: the 0x1F0-byte span opens with a frame-creating
 *           prologue and closes with jr ra, and analysis data-candidates on
 *           this target lists only 0x801F5F58, so the data lever is declined.
 *           Its row starts at its own glabel and ends where the next declared
 *           boundary begins, so the carve lever is declined. An opcode-masked
 *           scan of all 398 payloads in out/binaries found only this target's
 *           own copy, so the clone lever is ineligible.
 * @status partial
 * @match 98.39
 * @residual The single remaining difference is where the loop counter step
 *           fills a load delay slot. The original issues `addiu s2,s2,1` in
 *           the delay slot of the first pair load at offset 0x128 and leaves
 *           the delay slot at offset 0x190 empty; this candidate leaves the
 *           0x128 slot empty and issues the same instruction in the 0x190
 *           slot. The instruction multiset, every other instruction, the count
 *           and the size match the original exactly, and of eleven clean-C
 *           shapes measured with lift sweep nine land on the same swapped
 *           filler (do-while and for-loop spellings, the counter moved to the
 *           loop top, to the primitive stores and between two of them, a s32
 *           counter with a u8 cast compare, `+= 1u`, a u8 cast compare and
 *           two split projected-point locals) while a counter initialised in
 *           its declaration regresses to 115/124 and `++count` in the
 *           condition regresses to 115/126.
 */
void drawFlatQuadStrip(u8 shade) {
  QuadStripPoint pair[2];
  VECTOR point;
  u8 scratch[0x40];
  POLY_F4* prim;
  u8 count;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  GpuAppendPrim(2u, 0x0Cu);
  func_801AFE18(scratch);
  point.vx = FIELD_REF(s32, scratchWorkPointerAt1, 0x34u) - 0x20000;
  point.vy = FIELD_REF(s32, scratchWorkPointerAt1, 0x38u);
  point.vz = 0x02000000;
  func_801AFF04(&point, &pair[0]);
  point.vz = 0x05000000;
  func_801AFF04(&point, &pair[1]);
  count = 0u;
  do {
    point.vx += 0x10000;
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x3C0, 0), 0);
    linkGridPrimitive(point.vx, point.vy, 0, 0x0C);
    prim = (POLY_F4*)g_PrimCursor;
    func_8017A9A4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = pair[0].x;
    prim->y0 = pair[0].y;
    prim->x1 = pair[1].x;
    prim->y1 = pair[1].y;
    count++;
    point.vz = 0x02000000;
    func_801AFF04(&point, &pair[0]);
    point.vz = 0x05000000;
    func_801AFF04(&point, &pair[1]);
    prim->x2 = pair[0].x;
    prim->y2 = pair[0].y;
    prim->x3 = pair[1].x;
    prim->y3 = pair[1].y;
    prim->r0 = shade;
    prim->g0 = shade;
    prim->b0 = shade;
    linkGridPrimitive(point.vx, point.vy, 0, 0x18);
  } while (count < 4);
}
