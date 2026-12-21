#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. The body
 * re-materialises the cell at every site - the two draw-mode selections, the
 * two link calls, the semi-transparency arm and the tint word - because the
 * stores through the loaded pointer may alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad word cell at 0x1F80000C. The body takes this cell's address once,
 * keeps it in a register, and then uses offset 0 for the word store and for
 * each of the three byte re-reads of the grey tint, so the spelling below works
 * through a word pointer. */
extern u32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Shared three-vertex / four-vertex primitive seed helper at 0x8017A9A4: the
 * flat-quad seed the exact bmagic sibling renderFlatWedgesRadii gives its own
 * POLY_F4. */
extern void func_8017A9A4(void *primitive); /* @source 0x8017A9A4 */

/* Shared graphic-type query feeding the draw-mode texture-page selection: 0x25
 * and 0x15 are the two texture-page values its two cases name, as in the exact
 * sibling renderFullscreenVerticesMirrored. */
s32 GetGraphType(void);

/* @source 0x801EFCA0
 * @behavior Full-screen translucent flat quad drawer of this overlay, reached
 *           by the single jal of the overlay step at 0x801EF31C while work bytes
 *           0 and 0x29 are set. It takes no arguments and returns nothing. It
 *           first picks a draw-mode word by graph type: when GetGraphType
 *           returns 1 or 2 the word is the low two bits of work byte 0xB shifted
 *           left three and masked with 0x25, otherwise the same two bits shifted
 *           left five and masked with 0x15; the query is issued once per test
 *           with no cached answer, and the arms share one store. It seeds
 *           SetDrawMode at g_PrimCursor with dfe 0, dtd 1 and that word, and
 *           appends the 0xC-byte draw-mode packet at the work object's byte
 *           0x29.
 *           It then takes a POLY_F4 at g_PrimCursor, seeds it through
 *           0x8017A9A4, marks it semi-transparent with work byte 0xB, publishes
 *           work byte 0xA times fifteen plus fifteen into the scratchpad word
 *           0x1F80000C through a register-held pointer, and writes the four
 *           vertices of the 320x240 screen rectangle in order: (0,0), (0x13F,0),
 *           (0,0xEF), (0x13F,0xEF). It paints the single colour word of the flat
 *           quad with the low byte of that scratchpad word, re-read three times
 *           for the red, green and blue channels, and closes the quad with a
 *           0x18-byte packet at the same link index. The 0x20-byte frame keeps
 *           $ra at 0x1C and $s0 at 0x18 across the calls. The role of work byte
 *           0x29 and of the scratchpad word beyond the tint is not established
 *           here, so both stay address-anchored. Representation notes: a plain
 *           `u32 *` pointer to 0x1F80000C measured 75 of 91 instructions and 352
 *           bytes, because the compiler forwarded the stored tint into the first
 *           channel store instead of reloading the word and materialized the
 *           pointer ahead of the tint read; making that pointer volatile keeps
 *           all three reloads and the original order and measured 91 of 91 and
 *           364 of 364 bytes, as did three volatile absolute word accesses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFullscreenTintQuad(void) {
  POLY_F4 *prim;
  volatile u32 *shade;
  s32 mode;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    mode = ((g_battle_work[0xB] & 3) << 7) | 0x25;
  } else {
    mode = ((g_battle_work[0xB] & 3) << 5) | 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, mode, 0);
  GpuAppendPrim(g_battle_work[0x29], 0xC);

  prim = (POLY_F4 *)g_PrimCursor;
  func_8017A9A4(prim);
  SetSemiTrans(prim, g_battle_work[0xB]);
  shade = &scratchpadCentreYState;
  *shade = g_battle_work[0xA] * 15 + 15;
  prim->x0 = 0;
  prim->y0 = 0;
  prim->x1 = 0x13F;
  prim->y1 = 0;
  prim->x2 = 0;
  prim->y2 = 0xEF;
  prim->x3 = 0x13F;
  prim->y3 = 0xEF;
  prim->r0 = *shade;
  prim->g0 = *shade;
  prim->b0 = *shade;
  GpuAppendPrim(g_battle_work[0x29], 0x18);
}
