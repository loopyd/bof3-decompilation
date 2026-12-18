#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

typedef struct ScratchScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} ScratchScreenPoint;

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void renderRadialArcShade(s16 centre_x, s16 centre_y, s16 radius,
                          s16 centre_shade, s16 arc_shade);

/* @source 0x801F35D8
 * @behavior Entry 3 of the work state byte 1 handler run at 0x801F50A8. It
 *           pushes the GTE matrix stack, fills the 0x20-byte projection scratch
 *           through 0x801AFE18, projects the work record position triple at
 *           0x34/0x38/0x3C through 0x801AFF04 and pops the matrix stack. It then
 *           stores the projected screen pair into the work halfwords 0x2E and
 *           0x30, lowers the radius halfword 0x32 by 0x14 and the channel word
 *           0x0C by 0x10, and draws the radial arc shade 0x801F4138 from the
 *           projected pair, the lowered radius, the lowered centre shade word's
 *           low halfword and the arc shade halfword 0x10. Finally it decrements
 *           the record countdown byte 0x09 and, on the frame the byte reaches
 *           zero, runs the shared work-flag reset helper 0x80196070. Takes no
 *           arguments and returns nothing; its 0x58-byte frame holds the
 *           position vector, projected screen entry and projection scratch and
 *           keeps $ra at 0x50.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepRadialFadeReset(void) {
  VECTOR position;
  ScratchScreenPoint screen;
  u8 scratch[0x20];

  PushMatrix();
  func_801AFE18(scratch);
  position.vx = *(s32*)(scratchpadWorkPointer + 0x34);
  position.vy = *(s32*)(scratchpadWorkPointer + 0x38);
  position.vz = *(s32*)(scratchpadWorkPointer + 0x3c);
  func_801AFF04(&position, &screen);
  PopMatrix();
  *(u16*)(scratchpadWorkPointer + 0x2e) = screen.x;
  *(u16*)(scratchpadWorkPointer + 0x30) = screen.y;
  *(s32*)(scratchpadWorkPointer + 0x0c) -= 0x10;
  *(u16*)(scratchpadWorkPointer + 0x32) -= 0x14;
  renderRadialArcShade(*(s16*)(scratchpadWorkPointer + 0x2e),
                       *(s16*)(scratchpadWorkPointer + 0x30),
                       (s16)*(u16*)(scratchpadWorkPointer + 0x32),
                       *(s16*)(scratchpadWorkPointer + 0x0c),
                       *(s16*)(scratchpadWorkPointer + 0x10));
  if (--scratchpadWorkPointer[9] == 0) {
    stateClearWorkHead();
  }
}
