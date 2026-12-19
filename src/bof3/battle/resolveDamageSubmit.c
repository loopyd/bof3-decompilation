#include "bof3/battle/battle03_internal.h"

void func_800AAC88(s16 arg0, u8 arg1); /* @source 0x800AAC88 */
void setupActionTargetSlot(s16 arg0, u8 arg1); /* @source 0x800AAEBC */
void func_8009D198(void); /* @source 0x8009D198 */
s32  func_80165F68(u8 arg0, u8 arg1); /* @source 0x80165F68 */
void func_800AB834(void); /* @source 0x800AB834 */
void func_800AB910(void); /* @source 0x800AB910 */
void dispatchLocalPanelSlots(void); /* @source 0x8009BBE8 */

/* Subject cells the pass publishes for the selection handlers that run after
 * it: 0x8014639C holds the scratch work pointer, 0x801463A0 the subject
 * halfword pair inside the current enemy work record at +0xF4 and 0x80146394
 * the scratch work selector byte. Each address is bound as its own symbol
 * because the original reaches it as its own displacement (`sw %lo(selectionRecordPointerState)`,
 * `lw %lo(selectionResultPointerState)`). The 0x801463A0 cell is volatile: the original reloads
 * it for the +0x06 and +0x08 clears and for the resolved damage halfword
 * instead of forwarding the pointer it just stored. */
extern u8*  selectionRecordPointerState;   /* @source 0x8014639C @kind data */
extern s16* volatile selectionResultPointerState; /* @source 0x801463A0 @kind data */
extern volatile u8 damageTargetIndexState; /* @source 0x80146394 @kind unknown */
/* Damage-gate halfwords the status handlers accumulate into; this pass folds
 * 0x801463D8 into the enemy work flags at +0x82, clears it and hands the cell
 * to dispatchLocalPanelSlots, and clears the companion 0x801463DA gate. */
extern u16  D_801463D8; /* @source 0x801463D8 @kind unknown */
extern u16  targetStatusGateState; /* @source 0x801463DA @kind unknown */
/* In-payload destination of the 0x20-byte subject block copy. */
extern u8   D_801EC2E8[]; /* @source 0x801EC2E8 @kind data */

/* Byte view of the 0x20-byte block the pass snapshots out of the current enemy
 * work record at +0xA0: every member is a byte, so the copy keeps the
 * original's unaligned lwl/lwr + swl/swr word moves instead of aligned lw/sw
 * pairs. */
typedef struct Battle03EnemySubjectBlock {
  u8 bytes_00[0x20];
} Battle03EnemySubjectBlock;

/* @source 0x801E3C14
 * @behavior Enemy selection pass entry 0 of the scratch work-byte-3 table
 * 0x801EB424: publishes the scratch work pointer cell 0x8014639C, the enemy
 * work subject halfword cell 0x801463A0 (record +0xF4) and the scratch work
 * selector byte 0x80146394, clears the record halfword +0xF8, the subject bytes
 * +0x06/+0x08 and the damage gates 0x801463D8/0x801463DA, then copies the
 * record block +0xA0 to 0x801EC2E8. It selects the action through
 * the battle mode byte 0x80146375: mode 1 resolves the damage through
 * stateResolvedDamageTarget for actor byte 0x80146374 and target byte
 * 0x80146384 and stores the halfword in the subject +0x04, while modes 4 and 5
 * call func_8009D198. While the 0x801462EA byte is set it runs the current
 * enemy work handler +0xE4 with argument 1. A record byte +0xFC bit 1 with a
 * zero +0xF8 returns early after storing 3 into scratch work byte +0x02. While
 * record word +0x100 has no 0x200 bit the pass raises the enemy script byte
 * helper stateDeriveScriptFlag with class 4 for mode 1, for mode 5 when the
 * func_80165F68 result for the 0x801463C0 halfword has no 0x04 bit, and for
 * mode 4 when the 0x801CA718 kind-keyed byte (+0x14 stride) has no 0x04 bit. It
 * replays the pending halves +0xF8/+0xFA through func_800AAC88/setupActionTargetSlot
 * gated by record byte +0xFC bits 1 and 2, ORs the accumulated 0x801463D8 gate
 * into record halfword +0x82, clears that gate cell and calls dispatchLocalPanelSlots.
 * For a positive +0xF8 it clears scratch work byte +0x09 and, when the
 * 0x801462E8 halfword carries bit 0x80,
 * calls submitPositionEffect on the scratch work with 0x10/0x10/0x10/0, then raises
 * record bit 0x4000; a nonzero +0x94 instead submits the work effect variant
 * of the +0xE8 effect halfword while 0x801462EA is set. A negative +0xF8 or
 * +0xFA raises front-end cue 0x206. Finally, while the 0x801462E8 halfword has
 * no 0x2000 bit, mode 1 and mode 4 with the 0x801CA71C kind mask bit 0x800
 * call func_800AB834/func_800AB910, and the pass clears the 0x801462E8 bit
 * 0x80, runs enemyReadyOrHelper1 and advances scratch work byte +0x03.
 * @status partial
 * @match 98.10
 * @residual 310/316 instructions matched at 1264 bytes. From +0x0008 the
 * opening block loads the current enemy work cell into a0 instead of v1 and
 * the selector into v1 instead of a0. The selector load follows the scratch
 * pointer publish, and the record +0xF8 clear follows the two subject clears.
 * The remainder of the body matches. The two subject clears use volatile
 * field views to retain the original ordered pointer reloads and stores.
 */
void resolveDamageSubmit(void) {
  Battle03LocalWork* work;
  u16*               gate;
  u16                kind;
  u8*                mode;
  u8                 selector;
  Battle03EnemyWork* record;

  work = D_1F800044;
  record = battleCurrentEnemyWork;
  targetStatusGateState = 0;
  D_801463D8 = 0;
  selectionRecordPointerState = (u8*)work;
  selector = work->unk_05;
  selectionResultPointerState = (s16*)((u8*)record + 0xF4);
  damageTargetIndexState = selector;
  ((volatile s16*)selectionResultPointerState)[3] = 0;
  *(volatile u8*)(selectionResultPointerState + 4) = 0;
  record->unk_f8 = 0;
  *(Battle03EnemySubjectBlock*)D_801EC2E8 =
      *(Battle03EnemySubjectBlock*)((u8*)battleCurrentEnemyWork + 0xA0);
  switch (battleActionModeState) {
  case 1u:
    selectionResultPointerState[2] =
        stateResolvedDamageTarget(actingBattlerIndex, battleTargetCode);
    break;
  case 4u:
  case 5u:
    func_8009D198();
    break;
  default:
    break;
  }
  if (enemyHandlerMode != 0u) {
    battleCurrentEnemyWork->unk_e4(1);
  }
  if (((battleCurrentEnemyWork->unk_fc & 1u) != 0u) &&
      ((s16)battleCurrentEnemyWork->unk_f8 == 0)) {
    D_1F800044->unk_02 = 3;
    return;
  }
  if ((battleCurrentEnemyWork->unk_100 & 0x200u) == 0u) {
    mode = (u8*)&battleActionMode;
    if (*mode == 1u) {
      stateDeriveScriptFlag(4);
    }
    if (*mode == 5u) {
      kind = BATTLE_GLOBAL_HALF_63C0;
      if ((func_80165F68(kind >> 8, kind & 0xFFu) & 4) == 0) {
        stateDeriveScriptFlag(4);
      }
    }
    if (battleActionModeState == 4u) {
      if ((selectionKindFlagsTable[(u32)BATTLE_GLOBAL_HALF_63C0 * 0x14u] & 4u) == 0u) {
        stateDeriveScriptFlag(4);
      }
    }
  }
  if ((battleCurrentEnemyWork->unk_fc & 1u) != 0u) {
    func_800AAC88((s16)battleCurrentEnemyWork->unk_f8,
                  D_1F800044->unk_05);
  }
  if ((battleCurrentEnemyWork->unk_fc & 2u) != 0u) {
    setupActionTargetSlot((s16)battleCurrentEnemyWork->unk_fa,
                  D_1F800044->unk_05);
  }
  gate = &D_801463D8;
  battleCurrentEnemyWork->unk_82 |= *gate;
  *gate = 0;
  dispatchLocalPanelSlots();
  if ((s16)battleCurrentEnemyWork->unk_f8 > 0) {
    if (battleCurrentEnemyWork->unk_94 == 0u) {
      D_1F800044->unk_09 = 0;
      if ((BATTLE_GLOBAL_HALF_62E8 & 0x80u) != 0u) {
        submitPositionEffect(D_1F800044, 0x10, 0x10, 0x10, 0);
      }
      battleCurrentEnemyWork->unk_82 = 0x4000u;
    } else if (enemyHandlerMode != 0u) {
      submitEffectUnlessUnset(battleCurrentEnemyWork->unk_e8[2]);
    }
  }
  if (((s16)battleCurrentEnemyWork->unk_f8 < 0) ||
      ((s16)battleCurrentEnemyWork->unk_fa < 0)) {
    queueFrontendCue(0x206u);
  }
  if ((BATTLE_GLOBAL_HALF_62E8 & 0x2000u) == 0u) {
    if (battleActionModeState == 1u) {
      func_800AB834();
      func_800AB910();
    }
    if (battleActionModeState == 4u) {
      if ((selectionKindMaskTable[BATTLE_GLOBAL_HALF_63C0].mask_00 & 0x800u) != 0u) {
        func_800AB834();
        func_800AB910();
      }
    }
  }
  *(u16*)&BATTLE_GLOBAL_HALF_62E8 &= 0xFF7Fu;
  enemyReadyOrHelper1();
  D_1F800044->unk_03++;
}
