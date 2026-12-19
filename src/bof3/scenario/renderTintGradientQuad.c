#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8017A9E0(void* arg0);

/* @source 0x801F81D8
 * @behavior Draws one semi-transparent textured Gouraud quad at the screen
 * pair passed in $a0/$a1, 0x18 by 0x30 pixels: it seeds the primitive at
 * g_PrimCursor through func_8017A9E0, writes the four corner pairs from the
 * two arguments, and reads the scratchpad work object through 0x1F800044 for
 * the four texture coordinate pairs around work bytes 0x2E and 0x30 (minus
 * and plus 0xC in u, minus 0x25 and plus 0xB in v). Vertices 0 and 1 take
 * work byte 0x5D as their grey colour and vertices 2 and 3 take work byte
 * 0x5E, the texture page comes from GetTPage(2, 1, 0x340, 0x100), the quad
 * is marked semi-transparent with SetSemiTrans and it is linked through
 * linkGridPrimitive with the work words at 0x34 and 0x38, slot 1 and the 0x34-byte
 * POLY_GT4 size. It takes two arguments and returns nothing; its 0x28-byte
 * frame keeps $ra and $s0-$s4.
 *
 * Evidence: the two in-payload callers rampRecordTint (0x801F7E2C) and
 * decayCounterPair (0x801F7F5C) each project the tint anchor through
 * func_801F83AC and then pass the resulting halfword pair to this function.
 * Its shape seed is the still-assembled sibling renderRecordTintQuad
 * (0x801F7FFC), whose body differs only in its colour expressions (the
 * constant 0x90 first pair and the two work bytes plus 0x20 split across the
 * green channels); this span stores its own work byte 0x5D to both first
 * vertices and work byte 0x5E to both last vertices, and was written from
 * this span's own bytes with that sibling's statement order.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F81D8 is one declared row ending at the next
 * declared entry 0x801F83AC; the clone lever is ineligible because no
 * byte-identical twin exists (the only matching body, renderRecordTintQuad,
 * differs in its stored colour expressions).
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintGradientQuad(s16 arg0, s16 arg1) {
  POLY_GT4* prim;
  u8 grey0;
  u8 grey1;

  prim = (POLY_GT4*)g_PrimCursor;
  grey0 = scratchpadWorkPointer[0x5D];
  grey1 = scratchpadWorkPointer[0x5E];
  func_8017A9E0(prim);
  prim->x0 = arg0;
  prim->y0 = arg1;
  prim->x1 = arg0 + 0x18;
  prim->y1 = arg1;
  prim->x2 = arg0;
  prim->y2 = arg1 + 0x30;
  prim->x3 = arg0 + 0x18;
  prim->y3 = arg1 + 0x30;
  prim->u0 = scratchpadWorkPointer[0x2E] - 0xC;
  prim->v0 = scratchpadWorkPointer[0x30] - 0x25;
  prim->u1 = scratchpadWorkPointer[0x2E] + 0xC;
  prim->v1 = scratchpadWorkPointer[0x30] - 0x25;
  prim->u2 = scratchpadWorkPointer[0x2E] - 0xC;
  prim->v2 = scratchpadWorkPointer[0x30] + 0xB;
  prim->u3 = scratchpadWorkPointer[0x2E] + 0xC;
  prim->v3 = scratchpadWorkPointer[0x30] + 0xB;
  prim->r0 = grey0;
  prim->g0 = grey0;
  prim->b0 = grey0;
  prim->r1 = grey0;
  prim->g1 = grey0;
  prim->b1 = grey0;
  prim->r2 = grey1;
  prim->g2 = grey1;
  prim->b2 = grey1;
  prim->r3 = grey1;
  prim->g3 = grey1;
  prim->b3 = grey1;
  prim->tpage = GetTPage(2, 1, 0x340, 0x100);
  SetSemiTrans(prim, 1);
  linkGridPrimitive(*(s32*)(scratchpadWorkPointer + 0x34),
                *(s32*)(scratchpadWorkPointer + 0x38), 1, 0x34);
}
