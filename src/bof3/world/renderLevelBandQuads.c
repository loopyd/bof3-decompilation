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

/* @source 0x801F2F44
 * @behavior Eight-band textured quad drawer called with a level index by this
 *           overlay's first-table handlers 0x801F2D84 and 0x801F2EC0 and with
 *           the constant 7 by handler 0x801F2E28. It reads the shared frame
 *           counter's low three bits as a phase, scales that phase by the
 *           level argument to form the band, and seeds the record's two
 *           position spans ((+0x36 - 0x80) << 7) and ((+0x3A - 0x80) << 7)
 *           together with the negated half of the record's signed halfword
 *           +0x3E. It then runs eight bands: each stamps a POLY_FT4 at
 *           g_PrimCursor with SetPolyFT4 and SetShadeTex off, fills the
 *           scratchpad vector at 0x1F800014 with the x span, the y span and the
 *           edge depth minus the band minus eight times the accumulator,
 *           projects it with RotTransPers into the screen pair at 0x1F800034,
 *           spreads the four quad corners by band/16 + 4 + (i < 4 ? half
 *           the accumulator : twice the level) around that pair, hands the
 *           primitive to 0x80155560 packed with 0xBA009124 and the band slice
 *           shifted up seventeen divided by (8 - level) masked to 0xF80000, and
 *           queues it through 0x80155A08 with record words +0x34 and +0x38,
 *           kind 1 and size 0x28. The accumulator rises by the level per band.
 *           Takes the signed level as its only argument and returns nothing; the
 *           0x50-byte frame holds $ra and $s0 through $s7 and $fp.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderLevelBandQuads(s32 level) {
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
  s32 radius;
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
  i = 0;
  vec = scratchpadVectors;
  sxy = (long*)&projectedScreenPairState;
  for (acc = 0; i < 8; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    *(s16*)vec = xSpan;
    scratchpadEdgeZState = edge - band - acc * 8;
    scratchpadEdgeYState = ySpan;
    RotTransPers(vec, (long*)&projectedScreenPairState, &p, &flag);
    off = band / 16;
    radius = off + 4 + (i < 4 ? acc / 2 : level * 2);
    prim->x0 = prim->x2 = *(u16*)sxy - radius;
    prim->x1 = prim->x3 = *(u16*)sxy + radius;
    prim->y0 = prim->y1 = *(u16*)((u8*)sxy + 2) - radius;
    prim->y2 = prim->y3 = *(u16*)((u8*)sxy + 2) + radius;
    slice = (7 - i) * 8 + 7;
    slice -= phase;
    slice <<= 17;
    off = 8 - level;
    func_80155560(0xBA009124 | ((slice / off) & 0xF80000), prim, 1);
    acc += level;
    linkGridPrimitive(*(s32*)(D_1F800044 + 0x34), *(s32*)(D_1F800044 + 0x38), 1, 0x28);
  }
}
