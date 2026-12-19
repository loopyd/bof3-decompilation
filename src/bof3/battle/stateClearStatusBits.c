#include "bof3/battle/battle15_internal.h"

/* @source 0x800A36F0
 * @behavior Clears the status-word bits named by the input mask on the battler
 *   selected by the index byte, then, when the mask asks for the 0x20 bit and
 *   the battler still carries it, clears that bit and copies the three words of
 *   the battler's 0x78-byte defence row over the three words at the head of its
 *   action record. The record base is staged in the scratchpad work cell across
 *   the two helper calls, and the stored status word is read back and forwarded
 *   to 0x801DDAB4 before that cell is restored.
 * @status exact
 * @match 100.00
 * @residual none
 */
u16 stateClearStatusBits(u8 battler_index, u16 flags)
{
  u16 status;
  u16 applied;
  u8 *saved_work;

  if (battler_index < 3u) {
    status = sharedPositionXState[battler_index].status;
  } else {
    status = enemyActionRecordTable[battler_index - 3].status;
  }

  if (flags & 0x4000u) {
    status &= 0xBFFFu;
  }
  if (flags & 0x80u) {
    status &= 0xFF7Fu;
  }
  if (flags & 0x1u) {
    status &= 0xFFFEu;
  }
  if (flags & 0x2u) {
    status &= 0xFFFDu;
  }
  if (flags & 0x4u) {
    status &= 0xFFFBu;
  }
  if (flags & 0x40u) {
    status &= 0xFFBFu;
  }
  if (flags & 0x8u) {
    status &= 0xFFF7u;
  }
  if (flags & 0x10u) {
    status &= 0xFFEFu;
  }
  if (flags & 0x800u) {
    status &= 0xF7FFu;
  }

  if ((flags & 0x20u) && (status & 0x20u)) {
    status &= 0xFFDFu;
    if (battler_index < 3u) {
      sharedPositionXState[battler_index].unk_00 = slotTargetXTable[battler_index].unk_00;
      sharedPositionXState[battler_index].unk_04 = slotTargetXTable[battler_index].unk_04;
      sharedPositionXState[battler_index].unk_08 = slotTargetXTable[battler_index].unk_08;
    } else {
      enemyActionRecordTable[battler_index - 3].unk_00 = slotTargetXTable[battler_index].unk_00;
      enemyActionRecordTable[battler_index - 3].unk_04 = slotTargetXTable[battler_index].unk_04;
      enemyActionRecordTable[battler_index - 3].unk_08 = slotTargetXTable[battler_index].unk_08;
    }
  }

  if (battler_index < 3u) {
    submitBattleRecord((u8 *)partyWorkRecordTable + battler_index * 0x140u);
    saved_work = g_battle_work;
    sharedPositionXState[battler_index].status = status;
    applied = sharedPositionXState[battler_index].status;
    g_battle_work = (u8 *)partyWorkRecordTable + battler_index * 0x140u;
  } else {
    submitBattleRecord(battlerWorkRecordsTable + battler_index * 0x118u);
    saved_work = g_battle_work;
    enemyActionRecordTable[battler_index - 3].status = status;
    applied = enemyActionRecordTable[battler_index - 3].status;
    g_battle_work = battlerWorkRecordsTable + battler_index * 0x118u;
  }
  func_801DDAB4(applied);
  g_battle_work = saved_work;

  return status;
}
