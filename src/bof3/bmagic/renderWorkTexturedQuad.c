#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern s32 GetGraphType(void);

/* @source 0x801F01B8
 * @behavior Textured-quad emitter of this overlay's work-byte-2 handler group.
 *           Its only caller is callInvokeHelpersSet, which reaches it once work
 *           object bytes 0 and 2 are both nonzero, and the body reads no
 *           incoming register, so it takes none. It reads the shared graphic
 *           type twice and, when either answer is 1 or 2, selects the
 *           draw-mode texture page 0xA5, else 0x35 (the family formula ((type &
 *           3) << 7) | 0x25 with the selector 1 here and ((type & 3) << 5) | 0x15
 *           with selector 3 here). It links a 0xC-byte draw-mode packet through
 *           SetDrawMode at g_PrimCursor with dfe 0 and dtd 1, anchored at the
 *           work object projection words 0x34 and 0x38 with kind 2 through
 *           linkGridPrimitive. It then publishes the signed work byte 0x5E times 6
 *           into the scratchpad halfword at 0x1F80000A, stores unsigned work
 *           byte 0xA into the scratchpad halfword at 0x1F800000, takes a fresh
 *           g_PrimCursor POLY_FT4, seeds it with SetPolyFT4, marks it
 *           semi-transparent and writes four corners around the work object
 *           screen halfwords 0x2E (x) and 0x30 (y): each corner x is that
 *           halfword plus the mathCosineFixed sample of the corner angle scaled
 *           by the published radius and shifted right 12, and each corner y is
 *           the halfword 0x30 plus the mathSineFixed sample of the same angle.
 *           The corner angles are the constants 0x200, 0x600, 0xE00 and 0xA00,
 *           quarter points of the 12-bit circle, placing the four corners of a
 *           diamond whose half-diagonal is the work byte 0xA radius around the
 *           work screen pair. The texture is tpage GetTPage(0, 1, 0x340, 0x100)
 *           and clut GetClut(0, 0x1E2), and the uv rectangle is the fixed
 *           0x20-by-0x20 tile at (0, 0x80): u 0 on corners 0 and 2 and u 0x20
 *           on corners 1 and 3, v 0x80 on corners 0 and 1 and v 0xA0 on corners
 *           2 and 3. The quad red is unsigned work byte 0x5D plus the published
 *           halfword at 0x1F80000A and its green and blue are that halfword
 *           alone. Finally it links the 0x28-byte polygon at the same work
 *           projection words with kind 2 and returns, having stored nothing but
 *           the scratchpad cells and the primitive itself. The 0x28-byte frame
 *           holds $ra, $s1, $s0 and the fifth draw-mode argument at 0x10. No
 *           twin exists: the span was searched across every extracted payload
 *           under out/binaries in payload byte order with call-target immediates
 *           masked and no copy exists. The body follows the exact sibling
 *           renderTexturedScaledTimes statement by statement, with this span's
 *           own constants, texture page and tint source read from its bytes.
 * @status partial
 * @match 98.00
 * @residual 196/200 instructions, 800 bytes vs 796; tint and primitive pointer setup scheduled after the byte load at +0x007c
 */
void renderWorkTexturedQuad(void) {
  POLY_FT4 *primitive;
  u16 *tint;
  s32 graph;
  u8 *work;
  u8 *work2;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38), 2,
                0xC);
  work = g_battle_work;
  tint = &scratchpadCentreXState;
  primitive = (POLY_FT4 *)g_PrimCursor;
  *tint = ((s8)work[0x5E]) * 6;
  scratchpadTypeFlagsTable = work[0xA];
  SetPolyFT4(primitive);
  SetSemiTrans(primitive, 1);

  primitive->x0 = *(u16 *)(g_battle_work + 0x2E) +
                  ((mathCosineFixed(0x200) * scratchpadTypeFlagsTable) >> 12);
  primitive->y0 = *(u16 *)(g_battle_work + 0x30) +
                  ((mathSineFixed(0x200) * scratchpadTypeFlagsTable) >> 12);
  primitive->x1 = *(u16 *)(g_battle_work + 0x2E) +
                  ((mathCosineFixed(0x600) * scratchpadTypeFlagsTable) >> 12);
  primitive->y1 = *(u16 *)(g_battle_work + 0x30) +
                  ((mathSineFixed(0x600) * scratchpadTypeFlagsTable) >> 12);
  primitive->x2 = *(u16 *)(g_battle_work + 0x2E) +
                  ((mathCosineFixed(0xE00) * scratchpadTypeFlagsTable) >> 12);
  primitive->y2 = *(u16 *)(g_battle_work + 0x30) +
                  ((mathSineFixed(0xE00) * scratchpadTypeFlagsTable) >> 12);
  primitive->x3 = *(u16 *)(g_battle_work + 0x2E) +
                  ((mathCosineFixed(0xA00) * scratchpadTypeFlagsTable) >> 12);
  primitive->y3 = *(u16 *)(g_battle_work + 0x30) +
                  ((mathSineFixed(0xA00) * scratchpadTypeFlagsTable) >> 12);

  primitive->tpage = GetTPage(0, 1, 0x340, 0x100);
  primitive->clut = GetClut(0, 0x1E2);

  primitive->u0 = 0;
  primitive->v0 = 0x80;
  primitive->u1 = 0x20;
  primitive->v1 = 0x80;
  primitive->u2 = 0;
  primitive->v2 = 0xA0;
  primitive->u3 = 0x20;
  primitive->v3 = 0xA0;

  work2 = g_battle_work;
  primitive->r0 = work2[0x5D] + *tint;
  primitive->g0 = *tint;
  primitive->b0 = *tint;

  linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38), 2,
                0x28);
}
