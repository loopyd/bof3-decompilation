#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Per-pass signed scale bytes of this overlay's data blob at 0x801F3F84, the
 * two bytes +1 and -1. The original reloads the byte for each of the two
 * coordinate halves in each pass and leaves the sign extension to its own
 * shift pair, which a volatile view keeps. */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */
/* @source 0x801F3F84 @kind data */
extern volatile u8 D_801F3F84[];

/* Scratchpad work-record pointer cell published by the front end. The named
 * cell keeps the re-reads after each distance call as fresh pointer loads. */
/* @source 0x1F800044 @kind bss */
extern u8* scratchpadWorkPointer;

/* Scratchpad y component cell of the first of the four 8-byte vectors that
 * start at 0x1F800014 and are handed to RotTransPers4. */
/* @source 0x1F800016 @kind data */
extern s16 scratchpadEdgeYState; /* @source 0x1F800016 */

/* Texture-state filler of the main executable: completes the packet at the
 * given pointer with the packed texture page/colour word in its first
 * argument. */
/* @source 0x80155560 */
extern void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* Resident distance helper of the main executable: takes a fixed-point
 * coordinate pair and returns the signed distance as a halfword. */
/* @source 0x8015477C @kind unknown */
extern s16 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* @source 0x801F3070
 * @behavior Overlay draw routine of this area's byte-2 state handlers
 *           0x801F2CA0, 0x801F2F00 and 0x801F3000, which call it with mode 1
 *           and 0 respectively. It builds the scratchpad vector deck at
 *           0x1F800014 from the work record published at the scratchpad
 *           pointer cell 0x1F800044 and emits a 0x0C-byte DR_MODE followed by
 *           two 0x28-byte POLY_FT4 packets into ordering-table slot 6.
 *           The four deck x values all take ((record halfword 0x36 - 0x80) <<
 *           7) | 0x40. Each pass writes the two y column pairs around the
 *           record halfword 0x3A scaled by the pass byte D_801F3F84: corners 0
 *           and 2 take ((halfword - 0x7F) << 7) plus (record unsigned
 *           halfword 0x30 * signed pass byte) + 0x40, and corners 1 and 3 take
 *           ((halfword - 0x80) << 7) plus that product - 0x40. When the mode
 *           argument is non-zero, each corner depth is -sampleMapHeight over the
 *           fixed-point pair ((x + 0x4000) << 9, (y + 0x4000) << 9) halved
 *           less record unsigned halfword 0x3E, corners 0 and 1 subtracting a
 *           further 0x180; when the mode argument is zero, corners 0 and 1
 *           take record halfword 0x32 less 0x180 and corners 2 and 3 take that
 *           halfword unchanged. RotTransPers4 projects the deck into the
 *           primitive's four vertex pairs, func_80155560 fills its texture
 *           state from record word 0x0C | (0x1690000 | (0x130 - pass)), and
 *           GpuAppendPrim links the packet into slot 6. The draw mode is armed
 *           on the shared cursor before the loop: dfe 0, dtd 0, the depth
 *           chosen by GetGraphType (0x225 for graph types 1 and 2, 0x95
 *           otherwise) and a fifth argument of zero on the stack. Takes the
 *           mode by value and returns nothing; the 0x50-byte frame keeps $ra
 *           at 0x4C and $s0 through $s6 below it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRouteQuads(s32 arg0) {
  u8* setupWork;
  u8* work;
  SVECTOR* v;
  s16* vy;
  POLY_FT4* prim;
  s32 tpage;
  s32 i;
  s32 value;
  s32 prod;
  s32 scale;
  s16 x;
  s16 y;
  s32 mid;
  long depth;
  long flag;

  setupWork = SPAD_ADDR(u8, 0x44u);
  setupWork = *(u8**)setupWork;
  value = ((FIELD_REF(s16, setupWork, 0x36) - 0x80) << 7) | 0x40;
  SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x24u) =
      SPAD_REF(s16, 0x2Cu) = value;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(6, 0xC);
  i = 0;
  vy = &scratchpadEdgeYState;
  v = (SVECTOR*)((u8*)vy - 2);
  for (; i < 2; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);

    work = SPAD_ADDR(u8, 0x44u);
    work = *(u8**)work;
    scale = D_801F3F84[i];
    prod = FIELD_REF(u16, work, 0x30) * (s8)scale + 0x40;
    mid = FIELD_REF(s16, work, 0x3A);
    y = ((mid - 0x7F) << 7) + prod;
    vy[8] = y;
    vy[0] = y;
    scale = D_801F3F84[i];
    prod = FIELD_REF(u16, work, 0x30) * (s8)scale - 0x40;
    value = ((FIELD_REF(s16, work, 0x3A) - 0x80) << 7) + prod;
    vy[0xC] = value;
    vy[4] = value;

    if (arg0 != 0) {
      x = vy[-1];
      vy[1] = -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 -
              FIELD_REF(u16, scratchpadWorkPointer, 0x3E) - 0x180;
      vy[9] = -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 -
              FIELD_REF(u16, scratchpadWorkPointer, 0x3E);
      x = vy[3];
      y = vy[4];
      vy[5] = -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 -
              FIELD_REF(u16, scratchpadWorkPointer, 0x3E) - 0x180;
      vy[13] = -sampleMapHeight((x + 0x4000) << 9, (y + 0x4000) << 9) / 2 -
               FIELD_REF(u16, scratchpadWorkPointer, 0x3E);
    } else {
      vy[1] = vy[5] = FIELD_REF(u16, work, 0x32) - 0x180;
      vy[9] = vy[13] = FIELD_REF(u16, work, 0x32);
    }

    RotTransPers4(v, v + 1, v + 2, v + 3, (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);

    func_80155560((0x1690000 | FIELD_REF(u32, scratchpadWorkPointer, 0x0C)) |
                      (0x130 - i),
                  (void*)prim, 1);
    GpuAppendPrim(6, 0x28);
  }
}
