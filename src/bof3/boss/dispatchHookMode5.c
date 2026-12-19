#include "bof3/bof3.h"

/* Shared battle flag halfword and flag byte this overlay's hook tests and
 * raises; the two sit four apart and both live in the shared main executable,
 * so the generated undefined-syms map binds them. 0x80146328 is the shared
 * battle flag byte the sibling lifts of this overlay raise. */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */
extern u8 battlePhaseFlagState;  /* @source 0x801462ED @kind unknown */
extern u8 battleStateFlags;  /* @source 0x80146328 @kind unknown */

/* Shared battle state bytes of the mode-1 arm: 0x80146374 is the guard byte,
 * 0x80146375 the hook state byte the arm requires to read 4 and 0x80146384 the
 * enemy work record index mode 0 requires clear. */
extern u8 actingBattlerIndexState;  /* @source 0x80146374 @kind unknown */
extern u8 battleActionModeState;  /* @source 0x80146375 @kind unknown */
extern u8* battleRecordPointerState; /* @source 0x80146380 @kind unknown */
extern u8 D_80146384;  /* @source 0x80146384 @kind unknown */

/* Shared battle setup bytes and halfword the mode-5 arm writes: 0x80145FA8 and
 * 0x80145FA9 are bytes and 0x80145FAA the halfword that follows them. */
extern u8 battleSetupPhaseState;  /* @source 0x80145FA8 @kind unknown */
extern u8 battleSetupModeState;  /* @source 0x80145FA9 @kind unknown */
extern u16 battlerSetupStateTable; /* @source 0x80145FAA @kind unknown */

/* Shared battle setup word whose bits 0x1 and 0x2 this dispatcher raises and
 * clears, and the shared halfword the mode-3 arm tests for zero. */
extern u32 battlerFlagRecords; /* @source 0x80145FB8 @kind unknown */
extern u16 partyCurrentHpTable; /* @source 0x80145F18 @kind unknown */

/* Mode tuple bytes the mode-1 arm seeds and the countdown byte the mode-2 arm
 * decrements. 0x801462E0 and 0x801462E1 are the leading bytes of the shared
 * three-byte battle mode tuple. */
extern u8 D_801462E5; /* @source 0x801462E5 @kind unknown */
extern u8 D_801462E0; /* @source 0x801462E0 @kind unknown */
extern u8 D_801462E1; /* @source 0x801462E1 @kind unknown */

/* Shared effect mode byte, descriptor slot and descriptor source block of the
 * mode-1 arm: the arm raises the effect mode byte 0x801483C3, copies twelve
 * bytes from the 0x801CB06C block into the 0x80149298 descriptor slot and
 * queues that slot as an event row. */
extern u8 battleEffectModeState;   /* @source 0x801483C3 @kind data */
extern u8 D_80149298[]; /* @source 0x80149298 @kind data */
extern u8 D_801CB06C[]; /* @source 0x801CB06C @kind data */

/* Scratchpad work-object pointer cell. The mode-1 arm publishes 0x80145E90
 * (0x80145FB8 minus 0x128) here, the work record base the shared battle
 * records are indexed from. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared main-executable services, each bound by this target's generated
 * undefined_funcs_auto row: 0x801501E4 is the bounded string copy,
 * 0x801DE560 queues an event row and 0x8014D6B8 requests a resource by id. */
void copyBoundedString(void* destination, void* source, u32 count); /* @source 0x801501E4 */
void func_801DE560(u8 arg0, u8 arg1, u8 arg2, u8 arg3, u32 arg4); /* @source 0x801DE560 */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* @source 0x800C1A44
 * @behavior Overlay hook-mode dispatcher, the third member of the handler trio
 * the exact installer publishBattleHooks13 publishes into the shared battle
 * hook slot 0x801463AC; no jal in this payload reaches it and the installer's
 * store is the only word naming it. It masks its byte argument with 0xFF and
 * switches through the seven-entry jump table at 0x800C1804; mode 4 and every
 * mode from 7 upward fall straight to the one return. Mode 0 raises bit 0x1 of
 * the shared battle flag byte 0x801462ED while bit 0x40 of the shared battle
 * flag halfword 0x801462E8 is set and the shared enemy work record index
 * 0x80146384 is clear. Mode 1, while the shared bytes 0x80146374 and 0x80146375
 * read 0 and 4 and the halfword at offset 2 of the record 0x80146380 points at
 * reads 0x78, raises bit 0x4 of the shared battle flag byte 0x80146328, clears
 * bit 0x2 of the shared setup word 0x80145FB8, copies 0xC bytes from the
 * 0x801CB06C block into the shared descriptor slot 0x80149298 through
 * copyBoundedString, queues one event row func_801DE560(1, 1, 0, 0x1E, 0x80149298),
 * stores 1 into the effect mode byte 0x801483C3, publishes 0x80145E90
 * (0x80145FB8 minus 0x128) into the scratchpad work-record pointer cell
 * 0x1F800044, requests resource 0x2C through selectActiveWorkSequence and stores 0x3C, 4
 * and 2 into the bytes 0x801462E5, 0x801462E0 and 0x801462E1. Mode 2, while bit
 * 0x4 of 0x80146328 is set, decrements the byte 0x801462E5 and returns 0xFF
 * while the decremented byte is non-zero, otherwise zero. Mode 3 clears bit 0x2
 * of 0x80145FB8 while the shared halfword 0x80145F18 reads zero. Mode 5, while
 * bit 0x1 of 0x801462ED is set, stores 4 into the bytes 0x80145FA9 and
 * 0x80146375, 0x40 into the bytes 0x80145FA8 and 0x80146384 and 0x78 into the
 * halfword 0x80145FAA. Mode 6 raises bit 0x2 of 0x80145FB8. Every arm returns
 * zero, which the void slot type drops, except the mode-2 decrement result.
 * Same outer shape, jump table base and modes 0, 3, 5 and 6 as the sibling
 * hook-mode dispatchers dispatchHookMode of BIN/BOSS/BOSS004.EMI#13 and
 * BIN/BOSS/BOSS001.EMI#13, whose mode-1 and mode-2 arms differ; this body adds
 * the mode-1 effect setup sequence and the mode-2 countdown decrement. The
 * switch emits the seven-entry `.rodata` jump table the original links at
 * 0x800C1804 inside the payload's leading table data, which the splat map
 * reads as the selectorCaseTargets textbin row, so target.toml carries that
 * address as a reviewed section placement for this function.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchHookMode(u8 mode) {
  switch (mode) {
  case 0:
    if ((battleFlagsState & 0x40) != 0 && D_80146384 == 0) {
      battlePhaseFlagState |= 0x1;
    }
    break;
  case 1:
    if (actingBattlerIndexState == 0 && battleActionModeState == 4 &&
        *(u16*)(battleRecordPointerState + 2) == 0x78) {
      u32* flag;

      battleStateFlags |= 0x4;
      flag = &battlerFlagRecords;
      *flag &= ~0x2;
      copyBoundedString(D_80149298, D_801CB06C, 0xC);
      func_801DE560(1, 1, 0, 0x1E, (u32)D_80149298);
      battleEffectModeState = 1;
      D_1F800044 = (u8*)flag - 0x128;
      selectActiveWorkSequence(0x2C);
      D_801462E5 = 0x3C;
      D_801462E0 = 4;
      D_801462E1 = 2;
    }
    break;
  case 2:
    if ((battleStateFlags & 0x4) != 0 && --D_801462E5 != 0) {
      return 0xFF;
    }
    break;
  case 3:
    if (partyCurrentHpTable == 0) {
      battlerFlagRecords &= ~0x2;
    }
    break;
  case 4:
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
  }
  return 0;
}
