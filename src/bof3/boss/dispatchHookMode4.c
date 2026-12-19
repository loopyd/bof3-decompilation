#include "bof3/bof3.h"

/* Shared battle flag halfword and flag byte this overlay's step handlers test
 * and raise; the two sit four apart and both live in the shared main
 * executable, so the generated undefined-syms map binds them. */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */
extern u8 battlePhaseFlagState;  /* @source 0x801462ED @kind unknown */

/* Shared battle state bytes of the mode-1 arm: 0x80146374 is the guard byte,
 * and 0x80146375 the hook state byte the arm requires to read 4. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */
extern u8 battleActionModeState; /* @source 0x80146375 @kind unknown */

/* Record pointer the mode-1 arm reads the halfword at its offset 2 from; the
 * cell is eleven above the hook state byte and holds the address of a shared
 * battle record. */
extern u8* battleRecordPointerState; /* @source 0x80146380 @kind unknown */

/* Shared enemy work record index the mode-5 arm stores 0x40 into. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared battle setup bytes and halfword the mode-5 arm writes: 0x80145FA8 and
 * 0x80145FA9 are bytes and 0x80145FAA the halfword that follows them. */
extern u8 battleSetupPhaseState;  /* @source 0x80145FA8 @kind unknown */
extern u8 battleSetupModeState;  /* @source 0x80145FA9 @kind unknown */
extern u16 battlerSetupStateTable; /* @source 0x80145FAA @kind unknown */

/* Shared battle setup word whose bits 0x1 and 0x2 this dispatcher raises and
 * clears. */
extern u32 battlerFlagRecords; /* @source 0x80145FB8 @kind unknown */

/* The two 0x118-byte-strided enemy work record halfwords the mode-1 arm sets:
 * 0x801EB6C4 and 0x801EB7DC start the two records and 0x801EB6D0 and
 * 0x801EB7E8 are twelve bytes into each of them. */
extern u16 enemyHpTable; /* @source 0x801EB6C4 @kind unknown */
extern u16 enemyMaxHpTable; /* @source 0x801EB6D0 @kind unknown */
extern u16 D_801EB7DC; /* @source 0x801EB7DC @kind unknown */
extern u16 D_801EB7E8; /* @source 0x801EB7E8 @kind unknown */

/* @source 0x800C1E88
 * @behavior Overlay hook-mode dispatcher, the third member of the handler trio
 * the installer publishBattleHooks publishes into the shared battle hook slot
 * 0x801463AC; no jal in this payload reaches it and the installer's store is
 * the only word naming it. It masks its argument with 0xFF and switches
 * through the seven-entry jump table at 0x800C1804; modes 2, 3, 4 and every
 * mode from 7 upward fall straight to the one return. Mode 0 raises bit 0x1 of
 * the shared battle flag byte 0x801462ED while bit 0x40 of the shared battle
 * flag halfword 0x801462E8 is set and the shared enemy work record index
 * 0x80146384 is clear. Mode 1, while the shared bytes 0x80146374 and
 * 0x80146375 read 0 and 4 and the halfword at offset 2 of the record
 * 0x80146380 points at reads 0x78, stores 1 into the four shared halfwords
 * 0x801EB6C4, 0x801EB6D0, 0x801EB7DC and 0x801EB7E8 and clears bit 0x2 of
 * the shared setup word 0x80145FB8. Mode 6 raises bit 0x2 of that word. Mode
 * 5, while bit 0x1 of 0x801462ED is set, stores 4 into the bytes 0x80145FA9
 * and 0x80146375, 0x40 into the bytes 0x80145FA8 and 0x80146384 and 0x78
 * into the halfword 0x80145FAA. Every arm returns zero; the installer stores
 * the address through a void slot type that drops the result. Same case-body
 * layout as the sibling dispatcher at 0x800C1C44 of BIN/BOSS/BOSS004.EMI#13
 * with that sibling's mode-3 arm omitted. The switch emits the seven-entry
 * `.rodata` jump table at 0x800C1804 inside this payload's leading `textbin`
 * row selectorCaseTargets, which target.toml carries as a section placement.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchHookMode(u8 mode) {
  switch (mode) {
  case 1:
    if (actingBattlerIndexState == 0 && battleActionModeState == 4 &&
        *(u16*)(battleRecordPointerState + 2) == 0x78) {
      u32* flag;

      flag = &battlerFlagRecords;
      enemyHpTable = 1;
      enemyMaxHpTable = 1;
      D_801EB7DC = 1;
      D_801EB7E8 = 1;
      *flag &= ~0x2;
    }
    break;
  case 0:
    if ((battleFlagsState & 0x40) != 0 && D_80146384 == 0) {
      battlePhaseFlagState |= 0x1;
    }
    break;
  case 5:
    if ((battlePhaseFlagState & 0x1) != 0) {
      battleSetupModeState = 4;
      battleActionModeState = 4;
      battleSetupPhaseState = 0x40;
      D_80146384 = 0x40;
      battlerSetupStateTable = 0x78;
    }
    break;
  case 6: {
    u32* flag2;

    flag2 = &battlerFlagRecords;
    *flag2 |= 0x2;
    break;
  }
  case 2:
  case 3:
  case 4:
    break;
  }
  return 0;
}
