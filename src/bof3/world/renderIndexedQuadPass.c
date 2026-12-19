#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared overlay state byte: bit 0x04 gates the whole drawing pass. */
extern u8 D_8014832E;

/* The four scratchpad vectors at 0x1F800014 this pass fills before projecting
 * them into the textured quad corners. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */
extern SVECTOR D_1F80001C; /* @source 0x1F80001C @kind data */
extern SVECTOR D_1F800024; /* @source 0x1F800024 @kind data */
extern SVECTOR scratchpadFarXState; /* @source 0x1F80002C @kind data */

/* The scratchpad screen pair at 0x1F800034/0x1F800036 the pass offsets into the
 * four quad corners. */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */

/* Per-quad column tables of the local pass table at 0x801F5994: four corner
 * depth bytes, the corner-order flag byte at 0x801F5998, and the per-pass
 * texture bytes after the flag. */
extern u8 D_801F5994[]; /* @source 0x801F5994 @kind data */
extern u8 D_801F5995[]; /* @source 0x801F5995 @kind data */
extern u8 D_801F5996[]; /* @source 0x801F5996 @kind data */
extern u8 D_801F5997[]; /* @source 0x801F5997 @kind data */
extern u8 D_801F5998[]; /* @source 0x801F5998 @kind data */

/* Shared distance helper of the main executable: returns the projected signed
 * distance of the coordinate pair. */
s16 sampleMapHeight(s32 coord_x, s32 coord_y); /* @source 0x8015477C */

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 arg0, void* arg1, s32 arg2); /* @source 0x80155560 */

/* Shared primitive linker of the main executable: links the packet at the
 * cursor with the given selector and size. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F49A0
 * @behavior Indexed textured-quad drawing pass, called with a pass selector
 *           of 0, 1 or 2 by the overlay step handlers. It returns immediately
 *           unless bit 0x04 of the shared overlay state byte at 0x8014832E is
 *           set. It then writes the scratchpad screen pair 0x1F800034 from the
 *           work record words 0x34 and 0x38 shifted right nine and biased by
 *           -0x4000, and runs sixteen passes, one per four-byte column pair of
 *           the 0x801F5994 table. Each pass picks the draw-mode texture page
 *           from GetGraphType (0x225 for type 1 or 2, 0x95 otherwise), seeds it
 *           on g_PrimCursor through SetDrawMode and links the 0xC-byte packet
 *           through linkGridPrimitive with selector (i >> 2) + (i & 3) - 1. It then
 *           seeds a POLY_FT4 at g_PrimCursor with SetPolyFT4 and SetShadeTex
 *           off, offsets the screen pair by (i & 3) << 7 in x and (i >> 2) <<
 *           7 in y, builds four scratchpad vectors around the screen point at
 *           plus/minus 0x40, takes each vector depth from the negated half
 *           distance sampleMapHeight returns minus the corner table byte at
 *           0x801F5994..0x801F5997 times the work halfword 0x32 divided by 128,
 *           projects the four vectors through RotTransPers4 into the primitive
 *           corners in the order selected by the flag byte 0x801F5998, fills
 *           the texture state through func_80155560 from the pass-selected byte
 *           at table offset 5 + pass packed with 0x2580 (nonzero pass) or
 *           0x2180 shifted left sixteen, and links the 0x28-byte packet through
 *           linkGridPrimitive with the same selector. Takes the pass selector as
 *           its only argument and returns nothing.
 * @status partial
 * @match 88.31
 * @residual All sixteen corner blocks and the RotTransPers4 calls match the
 *           original sequence; the residual is callee-saved register
 *           allocation swapping the vector base and table-index induction
 *           values (original s3 vector / s4 offset, candidate s4 vector /
 *           s3 offset), which also leaves the texture-selector block reading
 *           the table byte through a different address grouping and two
 *           instructions of the selector branch sequence different. The
 *           instruction count and size match the original exactly.
 */
void renderIndexedQuadPass(
    u32 pass) {
  POLY_FT4* prim;
  s32 i;
  s16 distance;
  long depth;
  long flag;
  u32 tpage;
  u32 selector;
  u32 texture;
  u8 flip;

  if ((D_8014832E & 4) == 0) {
    return;
  }
  projectedScreenPairState[0] = (u16)((*(s32*)(scratchpadWorkPointer + 0x34) >> 9) - 0x4000);
  projectedScreenPairState[1] = (u16)((*(s32*)(scratchpadWorkPointer + 0x38) >> 9) - 0x4000);
  i = 0;
  do {
    if (GetGraphType() == 1 || GetGraphType() == 2) {
      tpage = 0x225;
    } else {
      tpage = 0x95;
    }
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
    linkGridPrimitive(*(s32*)(scratchpadWorkPointer + 0x34),
                  *(s32*)(scratchpadWorkPointer + 0x38),
                  (s8)((i >> 2) + (i & 3) - 1), 0xC);
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    scratchpadVectors[0].vx = projectedScreenPairState[0] + ((i & 3) << 7) - 0x40;
    scratchpadVectors[0].vy = projectedScreenPairState[1] + ((i >> 2) << 7) - 0x40;
    distance = sampleMapHeight(((s16)(projectedScreenPairState[0] + ((i & 3) << 7) - 0x40) + 0x4000) << 9, ((s16)(projectedScreenPairState[1] + ((i >> 2) << 7) - 0x40) + 0x4000) << 9);
    scratchpadVectors[0].vz = -distance / 2 - ((D_801F5994[i << 3] * *(s16*)(scratchpadWorkPointer + 0x32)) / 128);
    scratchpadVectors[1].vx = projectedScreenPairState[0] + ((i & 3) << 7) + 0x40;
    scratchpadVectors[1].vy = projectedScreenPairState[1] + ((i >> 2) << 7) - 0x40;
    distance = sampleMapHeight(((s16)(projectedScreenPairState[0] + ((i & 3) << 7) + 0x40) + 0x4000) << 9, ((s16)(projectedScreenPairState[1] + ((i >> 2) << 7) - 0x40) + 0x4000) << 9);
    scratchpadVectors[1].vz = -distance / 2 - ((D_801F5995[i << 3] * *(s16*)(scratchpadWorkPointer + 0x32)) / 128);
    scratchpadVectors[2].vx = projectedScreenPairState[0] + ((i & 3) << 7) - 0x40;
    scratchpadVectors[2].vy = projectedScreenPairState[1] + ((i >> 2) << 7) + 0x40;
    distance = sampleMapHeight(((s16)(projectedScreenPairState[0] + ((i & 3) << 7) - 0x40) + 0x4000) << 9, ((s16)(projectedScreenPairState[1] + ((i >> 2) << 7) + 0x40) + 0x4000) << 9);
    scratchpadVectors[2].vz = -distance / 2 - ((D_801F5996[i << 3] * *(s16*)(scratchpadWorkPointer + 0x32)) / 128);
    scratchpadVectors[3].vx = projectedScreenPairState[0] + ((i & 3) << 7) + 0x40;
    scratchpadVectors[3].vy = projectedScreenPairState[1] + ((i >> 2) << 7) + 0x40;
    distance = sampleMapHeight(((s16)(projectedScreenPairState[0] + ((i & 3) << 7) + 0x40) + 0x4000) << 9, ((s16)(projectedScreenPairState[1] + ((i >> 2) << 7) + 0x40) + 0x4000) << 9);
    scratchpadVectors[3].vz = -distance / 2 - ((D_801F5997[i << 3] * *(s16*)(scratchpadWorkPointer + 0x32)) / 128);
    if (D_801F5998[i << 3] != 0) {
      RotTransPers4(&scratchpadVectors[0], &D_1F80001C,
                    &D_1F800024, &scratchpadFarXState,
                    (long*)&prim->x1, (long*)&prim->x0,
                    (long*)&prim->x3, (long*)&prim->x2, &depth, &flag);
    } else {
      RotTransPers4(&scratchpadVectors[0], &D_1F80001C,
                    &D_1F800024, &scratchpadFarXState,
                    (long*)&prim->x0, (long*)&prim->x1,
                    (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
    }
    flip = D_801F5998[i << 3];
    texture = D_801F5994[(i << 3) + pass + 5];
    selector = flip | 0x2580;
    if (pass == 0) {
      selector = flip | 0x2180;
    }
    func_80155560((selector << 16) | texture, prim, 1);
    linkGridPrimitive(*(s32*)(scratchpadWorkPointer + 0x34),
                  *(s32*)(scratchpadWorkPointer + 0x38),
                  (s8)((i >> 2) + (i & 3) - 1), 0x28);
    i++;
  } while (i < 0x10);
}
