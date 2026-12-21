#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every access re-reads this cell,
 * because a byte store through the record may alias it. */
extern u8* D_1F800044;

/* The scratchpad vector at 0x1F800014 the loop fills before each projection,
 * reached at this base for the vx lane, and the two constant halfword cells
 * for its vy and vz lanes.
 * @source 0x1F800014 @kind data
 */
extern SVECTOR scratchpadVectors[];

extern s16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */

/* Scratchpad screen pair RotTransPers fills: the projected x at 0x1F800034 and
 * the projected y at 0x1F800036, the second halfword at +2 of the first cell.
 * @source 0x1F800034 @kind data
 */
extern u16 projectedScreenPairState;

/* Shared frame counter of the main executable; its low three bits, reached
 * through a left shift of two, select the phase of the band.
 * @source 0x80143E6C @kind unknown
 */
extern s32 D_80143E6C;

/* Shared primitive cursor of the main executable. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Texture-state filler of the main executable: it writes the packed texture
 * page, texture window and colour lookup word into the primitive and starts
 * its texture-state run. */
extern void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* Primitive linker of the main executable: it links the 0x28-byte packet at
 * the cursor with the given kind and advances the cursor by the given size. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F36B4
 * @behavior Eight-band textured quad drawer called with a level index by this
 *           overlay's second-table handlers 0x801F3408 and 0x801F3630 and with
 *           the constant 7 by handler 0x801F3490. It reads the shared frame
 *           counter's low three bits as a phase, scales that phase by the level
 *           argument to form the band, and seeds the record's two position
 *           spans ((+0x36 - 0x80) << 7) and ((+0x3A - 0x80) << 7) together with
 *           the negated half of the record's signed halfword +0x3E. It then
 *           runs eight bands: each stamps a POLY_FT4 at g_PrimCursor with
 *           SetPolyFT4 and SetShadeTex off, re-reads the work record, fills the
 *           scratchpad vector at 0x1F800014 with the x span advanced by the
 *           record's direction word +0x0C times the band plus eight times the
 *           accumulator, the depth of the negated half, and the y span advanced
 *           the same way by direction word +0x10, projects it with
 *           RotTransPers into the screen pair at 0x1F800034, spreads the four
 *           quad corners by band/16 + 4 + (fourth band ? half the accumulator :
 *           twice the level) around that pair, hands the primitive to
 *           0x80155560 packed with 0xBA009124 and the band slice shifted up
 *           seventeen divided by (8 - level) masked to 0xF80000, clears the
 *           primitive's blue byte, and queues it through 0x80155A08 with record
 *           words +0x34 and +0x38, kind 3 and size 0x28. The accumulator rises
 *           by the level per band. Takes the signed level as its only argument and
 *           returns nothing; the 0x50-byte frame holds $ra and $s0 through $s7
 *           and $fp.
 * @status partial
 * @match 45.40
 * @residual Live comparison is 74 of 163 instructions on this side against the
 *           original 159 instructions and 636-byte span, with 652 bytes built
 *           here. The division carries its trap expansion under the object's
 *           -Wa,--expand-div profile. The residual has the same shape as the
 *           sibling renderLevelBandQuads: the divisor 8 - level is hoisted out
 *           of the loop into a callee-saved register where the original
 *           recomputes it inside the loop and keeps the negated half depth in
 *           that register, which leaves the frame larger and shuffles the
 *           loop counter and accumulator registers. Measured neutral: the
 *           band slice as two statements and the projection call through the
 *           pointer local against the fixed cell address.
 */
void renderLevelSteppedQuads(s32 level) {
  SVECTOR* vec;
  POLY_FT4* prim;
  long* sxy;
  u8* record;
  s32 xSpan;
  s32 ySpan;
  s32 edge;
  s32 phase;
  s32 band;
  s32 acc;
  s32 i;
  s32 off;
  s32 slice;
  long p;
  long flag;

  record = D_1F800044;
  phase = (D_80143E6C << 2) & 7;
  band = phase * level;
  xSpan = (*(s16*)(record + 0x36) - 0x80) << 7;
  ySpan = (*(s16*)(record + 0x3A) - 0x80) << 7;
  edge = (s16)(-((s16)*(u16*)(record + 0x3E) / 2));
  vec = scratchpadVectors;
  sxy = (long*)&projectedScreenPairState;
  acc = 0;
  for (i = 0; i < 8; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    record = D_1F800044;
    vec[0].vx = xSpan + (band + acc * 8) * (*(s32*)(record + 0xC));
    scratchpadEdgeZState = edge;
    scratchpadEdgeYState = ySpan + (band + acc * 8) * (*(s32*)(record + 0x10));
    RotTransPers(vec, sxy, &p, &flag);
    off = band / 16 + 4 + (i < 4 ? acc / 2 : level * 2);
    prim->x0 = prim->x2 = *(u16*)sxy - off;
    prim->x1 = prim->x3 = *(u16*)sxy + off;
    prim->y0 = prim->y1 = *(u16*)((u8*)sxy + 2) - off;
    prim->y2 = prim->y3 = *(u16*)((u8*)sxy + 2) + off;
    slice = (7 - i) * 8 + 7;
    slice -= phase;
    func_80155560(0xBA009124 | (((slice << 17) / (8 - level)) & 0xF80000), prim, 1);
    prim->b0 = 0;
    record = D_1F800044;
    acc += level;
    linkGridPrimitive(*(s32*)(record + 0x34), *(s32*)(record + 0x38), 3, 0x28);
  }
}
