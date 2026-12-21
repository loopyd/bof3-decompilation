#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 frontSelectionState;
extern u8 D_80181EBA[];
extern u8 D_80181EBB[];

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void startFrontendSession(void); /* @source 0x8015C088 */
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);

/* @source 0x801FD960
 * @behavior Progress-event handler for transition event 0x67: it returns 0
 * unless the shared event halfword D_80143F00 reads 0x67, scenario mode 3 is
 * clear through testSharedFlagBit(D_8014686C, 3), the second argument word does not
 * exceed 0x200000 and the first argument's high halfword is 0x4A or 0x4B. It
 * then runs startFrontendSession and queues func_8015D4F8 with the two 4-byte-stride
 * table bytes D_80181EBA and D_80181EBB at the shared selection index
 * frontSelectionState, levels 0x64 and 0x20, clears D_80146875, sets D_80146874 to 4 and
 * returns 1. Its 0x20-byte frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestFlag3Transition(u32 arg0, u32 arg1) {
  s32 index;

  if (D_80143F00 != 0x67) {
    return 0;
  }
  if (testSharedFlagBit(D_8014686C, 3) != 0) {
    return 0;
  }
  if ((s32)arg1 > 0x200000) {
    return 0;
  }
  if ((u32)(((s32)arg0 >> 16) - 0x4A) >= 2) {
    return 0;
  }
  startFrontendSession();
  index = (s32)frontSelectionState << 2;
  func_8015D4F8(D_80181EBA[index], D_80181EBB[index], 0x64, 0x20);
  D_80146874 = 4;
  D_80146875 = 0;
  return 1;
}
