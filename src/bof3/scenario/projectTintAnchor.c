#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u16 D_801468B6[]; /* @source 0x801468B6 @kind data */
extern u16 D_801468B8[]; /* @source 0x801468B8 @kind data */

/* @source 0x801F83AC
 * @behavior Projects the scratchpad work object's tint anchor into the
 * screen pair the caller passes in $a0. It builds a source SVECTOR from the
 * work object's word at 0x34 and word at 0x38 shifted right nine and biased
 * by -0x4000, and z equal to the negated signed halfword at 0x3E divided by
 * two, then projects it through RotTransPers into the caller's two halfwords
 * with local depth and flag words, storing the returned value into work word
 * 0x60. It also copies the work object's halfwords at 0x2E and 0x30 into the
 * halfword arrays D_801468B6 and D_801468B8 at byte stride 0x98 selected by
 * work byte 0xB, then subtracts 0xC from the projected x halfword and 0x25
 * from the projected y halfword. It takes the output pointer and returns
 * nothing; its 0x28-byte frame keeps $ra and the output pointer in $s0.
 *
 * Evidence: the three in-payload callers animateRecordTint (0x801F7D1C),
 * rampRecordTint (0x801F7E2C) and decayCounterPair (0x801F7F5C) each pass
 * their stack halfword pair at sp+0x10 and then hand the updated pair to a
 * tint-quad renderer (renderRecordTintQuad or renderTintGradientQuad), which
 * fixes the output pair as screen coordinates and the 0xC/0x25 bias as the
 * quad corner offset.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no in-payload data blob; the carve
 * lever is ineligible because 0x801F83AC is one declared row ending at the
 * next declared entry 0x801F8488; the clone lever is ineligible because no
 * byte-identical twin exists in the extracted payloads.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectTintAnchor(u16* arg0) {
  SVECTOR vertex;
  s32 depth;
  s32 flag;
  u8 index;

  index = scratchpadWorkPointer[0xB];
  D_801468B6[index * 0x4C] = *(u16*)(scratchpadWorkPointer + 0x2E);
  D_801468B8[index * 0x4C] = *(u16*)(scratchpadWorkPointer + 0x30);
  vertex.vx = (*(s32*)(scratchpadWorkPointer + 0x34) >> 9) - 0x4000;
  vertex.vy = (*(s32*)(scratchpadWorkPointer + 0x38) >> 9) - 0x4000;
  vertex.vz = (-*(s16*)(scratchpadWorkPointer + 0x3E)) / 2;
  *(s32*)(scratchpadWorkPointer + 0x60) = RotTransPers(
      &vertex, (long*)arg0, (long*)&depth, (long*)&flag);
  arg0[0] -= 0xC;
  arg0[1] -= 0x25;
}
