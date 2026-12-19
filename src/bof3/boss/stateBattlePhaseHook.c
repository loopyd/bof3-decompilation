#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into; the mode-3 arm publishes the enemy record 0x801EB630
 * through it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle mode halfword at 0x801462E0, read as a byte for the mode-1
 * gate and as a halfword for the mode-3 gate. */
extern u8 D_801462E0; /* @source 0x801462E0 @kind unknown */

/* Shared battle phase flag byte at 0x801462ED; the dispatcher gates its mode-3
 * arms on bits 0x20, 0x10, 0x1 and 0x2 and raises each bit it handles. */
extern u8 battlePhaseFlagState; /* @source 0x801462ED @kind unknown */

/* Shared battle flag halfword at 0x801462E8; the mode-3 cursor arm raises its
 * 0x40 bit and the mode-0 arms test that bit. */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* Shared battle flag word at 0x801462EC; the mode-3 gate masks bits 0x600 and
 * compares them with 0x200. */
extern u32 D_801462EC; /* @source 0x801462EC @kind unknown */

/* Base of the 0x140-stride local work record run at 0x80145E90 whose leading
 * word the mode-3 cursor arms mask with 0xFFFF00. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */

/* Shared battle setup bytes and halfwords the mode-3 and mode-0 arms stamp. */
extern u8 battleSetupPhaseState; /* @source 0x80145FA8 @kind unknown */
extern u8 battleSetupModeState; /* @source 0x80145FA9 @kind unknown */
extern u16 battlerSetupStateTable; /* @source 0x80145FAA @kind unknown */
extern u16 D_80145FAC; /* @source 0x80145FAC @kind unknown */
extern u16 D_80145FAE; /* @source 0x80145FAE @kind unknown */
extern u8 D_80145F3A; /* @source 0x80145F3A @kind unknown */
extern u8 D_80145F3C; /* @source 0x80145F3C @kind unknown */

/* Shared battle setup byte run the mode-3 block clears and the mode-3 gates
 * raise; each byte sits in one alternating event/state pair. */
extern u8 rankedOwnerListTable; /* @source 0x8014630C @kind unknown */
extern u8 D_8014630D; /* @source 0x8014630D @kind unknown */
extern u8 D_8014630E; /* @source 0x8014630E @kind unknown */
extern u8 D_8014630F; /* @source 0x8014630F @kind unknown */
extern u8 D_80146310; /* @source 0x80146310 @kind unknown */
extern u8 D_80146311; /* @source 0x80146311 @kind unknown */
extern u8 D_80146312; /* @source 0x80146312 @kind unknown */

/* Ranked-owner cursor byte the mode-3 cursor arms test against 4 and 6 and the
 * mode-0 arms test against 1 through 6, and the word it derives at 0x801463D0. */
extern u8 rankingCursor; /* @source 0x80146322 @kind unknown */
extern u8 rankingCount; /* @source 0x80146323 @kind unknown */
extern u32 battleTurnCounterState; /* @source 0x801463D0 @kind unknown */

/* Shared battle state byte the mode-3 cursor arm stamps with 0xFF. */
extern u8 battleActionModeState; /* @source 0x80146375 @kind unknown */

/* Shared byte the main program latches to 2 before each front-end action this
 * dispatcher starts. */
extern u8 D_8014864C; /* @source 0x8014864C @kind data */

/* Enemy work record base and cells the mode-3 and mode-0 arms stamp. */
extern u8 enemyReserveRecordsTable; /* @source 0x801EB630 @kind unknown */
extern u16 enemyHpTable; /* @source 0x801EB6C4 @kind unknown */
extern u8 D_801EB724; /* @source 0x801EB724 @kind unknown */
extern u8 D_801EB725; /* @source 0x801EB725 @kind unknown */
extern u32 enemyGuardFlagsTable; /* @source 0x801EB730 @kind unknown */

/* Shared action-slot allocator at 0x801E590C. */
u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-program front-end action helper at 0x80150224. */
void startFrontendAction(s32 action); /* @source 0x80150224 */

/* Shared main-program enemy script byte helper at 0x801E2314. */
void func_801E2314(u32 arg0); /* @source 0x801E2314 */

/* @source 0x800C2208
 * @behavior Overlay hook-mode dispatcher installed by the exact installer
 *           publishBattleHooksBackup into the shared battle hook slot
 *           0x801463AC; no jal in this payload reaches it and the installer
 *           store is its only reference. It masks its argument with 0xFF,
 *           rejects modes of six and above and switches through the six-entry
 *           jump table the original links at 0x800C1804; modes 1, 2, 4 and 5
 *           fall straight to the one return, which answers zero on every path.
 *           Mode 3 first, while bit 0x20 of the shared battle flag byte
 *           0x801462ED is clear and the shared mode byte 0x801462E0 reads 1,
 *           submits effect 8 as slot class 0 through the shared action-slot
 *           allocator claimFreeActionSlot and raises that bit. Next, while bit
 *           0x10 of 0x801462ED is clear and the halfword at 0x801462E0 reads 3,
 *           it stamps the setup bytes 0x80145FA9, 0x80145F3C, 0x801EB725 and
 *           0x80146323, raises bit 0x2 of the shared word
 *           0x801EB730, stamps 3 into 0x80145FA8 and the three bytes
 *           0x8014630D/0x8014630F/0x80146311, clears the six bytes
 *           0x80145F3A, 0x801EB724 and 0x8014630C/0E/10/12, and raises bit
 *           0x10 of 0x801462ED. It then tests three escalation gates in order:
 *           while bit 0x1 of 0x801462ED is clear it latches 2 into 0x8014864C,
 *           starts front-end action 0x19 and raises that bit; else while bit
 *           0x2 is clear it publishes the enemy record base 0x801EB630 into the
 *           scratchpad work pointer cell 0x1F800044, derives script byte 8 and
 *           raises that bit; else while bits 0x600 of 0x801462EC read 0x200 it
 *           latches 2 into 0x8014864C, starts front-end action 0x1A and raises
 *           bit 0x4. When all three gates hold bits already set, the ranked
 *           cursor 0x80146322 decides: on 4 it clears the halfwords 0x80145FAC
 *           and 0x80145FAE and stores 0xFF into 0x80146375 while the masked
 *           leading word of 0x80145E90 reads 0x10600, and otherwise raises bit
 *           0x40 of 0x801462E8 when either cursor 4 or cursor 6 is paired with a
 *           masked word reading 0x200. Mode 0 derives the word 0x801463D0 as
 *           (cursor >> 1) + 1 and then runs the ranked-cursor front-end action
 *           sequence: cursor 1 latches 2 into 0x8014864C and starts action
 *           0x1B; cursor 2 also stamps 1 into 0x80145FA9 and starts 0x1C;
 *           cursor 3 starts 0x1D; cursor 4, while bit 0x40 of 0x801462E8 is
 *           clear, stamps 4 into 0x80145FA9 and 0x46 into 0x80145FAA; cursor 5
 *           starts 0x1E; and cursor 6, while that bit is clear, latches 2 into
 *           0x8014864C, starts 0x1F, stamps 1 into 0x80145FA9 and 0x64 into
 *           0x80145F3A and stores 1 into the halfword 0x801EB6C4. Every mode-0
 *           action arm first writes 2 into 0x8014864C before its call. The
 *           0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10; the body takes a
 *           byte argument and returns zero. The switch emits the six-entry
 *           `.rodata` jump table the original links at 0x800C1804 inside this
 *           payload's leading modeSwitchJumpTable table data, so target.toml carries that
 *           address as a reviewed section placement for this function.
 * @status partial
 * @match 96.63
 * @residual one scheduling hunk in the mode-3 setup block: the 0x801EB730 load lands after the four 0x80145FA8/0x8014630D/0x8014630F/0x80146311 stores and holds v0 where the original issues it before those stores and holds v1 for them; the block, frame, jump table, and every other arm agree.
 */
s32 stateBattlePhaseHook(u8 mode) {
  u8 *phase_flags;
  u8 *gate_flags;

  switch (mode) {
  case 3:
    phase_flags = &battlePhaseFlagState;
    if ((*phase_flags & 0x20) == 0 && D_801462E0 == 1) {
      claimFreeActionSlot(0, 8);
      *phase_flags |= 0x20;
    }
    gate_flags = &battlePhaseFlagState;
    if ((*gate_flags & 0x10) == 0 &&
        *(u16 *)(void *)&D_801462E0 == 3) {
      battleSetupModeState = 1;
      D_80145F3C = 0x64;
      D_801EB725 = 2;
      rankingCount = 7;
      enemyGuardFlagsTable |= 2;
      battleSetupPhaseState = 3;
      D_8014630D = 3;
      D_8014630F = 3;
      D_80146311 = 3;
      D_80145F3A = 0;
      D_801EB724 = 0;
      rankedOwnerListTable = 0;
      D_8014630E = 0;
      D_80146310 = 0;
      D_80146312 = 0;
      *gate_flags |= 0x10;
    }
    phase_flags = &battlePhaseFlagState;
    if ((*phase_flags & 0x1) == 0) {
      D_8014864C = 2;
      startFrontendAction(0x19);
      *phase_flags |= 0x1;
      break;
    }
    if ((*phase_flags & 0x2) == 0) {
      g_battle_work = &enemyReserveRecordsTable;
      func_801E2314(8);
      *phase_flags |= 0x2;
      break;
    }
    if ((D_801462EC & 0x600) == 0x200) {
      D_8014864C = 2;
      startFrontendAction(0x1A);
      *phase_flags |= 0x4;
      break;
    }
    if (rankingCursor == 4) {
      if ((*(u32 *)(void *)partyWorkRecordTable & 0xFFFF00u) == 0x10600u) {
        D_80145FAC = 0;
        D_80145FAE = 0;
        battleActionModeState = 0xFF;
        break;
      }
      if ((*(u32 *)(void *)partyWorkRecordTable & 0xFFFF00u) == 0x200u) {
        battleFlagsState |= 0x40;
        break;
      }
    }
    if (rankingCursor == 6) {
      if ((*(u32 *)(void *)partyWorkRecordTable & 0xFFFF00u) == 0x200u) {
        battleFlagsState |= 0x40;
      }
    }
    break;
  case 0:
    battleTurnCounterState = (rankingCursor >> 1) + 1;
    if (rankingCursor == 1) {
      D_8014864C = 2;
      startFrontendAction(0x1B);
      break;
    }
    if (rankingCursor == 2) {
      D_8014864C = 2;
      battleSetupModeState = 1;
      startFrontendAction(0x1C);
      break;
    }
    if (rankingCursor == 3) {
      D_8014864C = 2;
      startFrontendAction(0x1D);
      break;
    }
    if (rankingCursor == 4) {
      if ((battleFlagsState & 0x40) == 0) {
        battleSetupModeState = 4;
        battlerSetupStateTable = 0x46;
        break;
      }
    }
    if (rankingCursor == 5) {
      D_8014864C = 2;
      startFrontendAction(0x1E);
      break;
    }
    if (rankingCursor == 6) {
      if ((battleFlagsState & 0x40) == 0) {
        D_8014864C = 2;
        startFrontendAction(0x1F);
        battleSetupModeState = 1;
        D_80145F3A = 0x64;
        enemyHpTable = 1;
      }
      break;
    }
    break;
  case 1:
  case 2:
  case 4:
  case 5:
    break;
  }
  return 0;
}
