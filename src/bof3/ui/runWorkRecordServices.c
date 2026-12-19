#include "bof3/ui/game00_internal.h"

extern void func_8014D290(void);

/* @behavior Walks the records backward and runs the phase-selected shared service.
 * @source 0x801BDAB8
 * @status exact
 * @match 100.00
 * @residual none
 */
void runWorkRecordServices(void) {
  s32 index;
  s32 offset;

  for (index = D_80146254 - 1; index >= 0; index--) {
    offset = index * 0x140;
    if ((partyWorkRecordTable[offset] & 0x40) == 0) {
      g_game_work = (struct GameWorkArea*)&partyWorkRecordTable[offset];
      if (D_80143BB0 == 3) {
        func_8014D260();
      } else {
        func_8014D290();
      }
    }
  }
}
