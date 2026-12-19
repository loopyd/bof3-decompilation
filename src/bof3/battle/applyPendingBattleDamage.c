#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x8009D198
 * @behavior Applies the pending damage pair of the active battle selection
 *   record pointed to by selectionRecordPointerState.record to the battler named by the index byte
 *   damageTargetIndexState (below 3 the 0x140-stride local-work record based at
 *   0x80145F18, otherwise the 0x118-stride enemy-work record based at
 *   0x801EB6C4), then dispatches the current battle mode's action handler.
 *   Marks the target status byte with 0x31, consumes the mode-scaled counter
 *   of actingBattlerWorkIndex, clears the pair when either record flag word holds
 *   0x10000, then clamps and consumes the record halfwords +0x04 and +0x06.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyPendingBattleDamage(void) {
  u32 index;
  u32 mode;
  u16* counter;
  u8* state;
  u16 value;
  u16 first_current_value;
  u8 byte_limit;
  s16 amount;

  index = *(u8*)&damageTargetIndexState;
  if (index < 3) {
    battleActiveRecordState[index].status |= 0x31;
  } else {
    enemyReserveStatusState[index - 3].status |= 0x31;
  }

  if ((battleState != 4u) || (*(u16*)&battleStateCode != 0xa3u)) {
    u32 pending_index;
    pending_index = *(u8*)&actingBattlerWorkIndex;
    if (pending_index < 3u) {
      if ((battlerFlagRecords[pending_index].flags_00 & 0x80u) != 0u) {
        counter = &selectionUpperRateState;
        *counter = (u16)(*counter * (partyDamageMultiplierState[pending_index * 0x140] + 1));
        ((u8*)battleActiveRecordState)[pending_index * 0x140 + 0x19] = 0u;
        battlerFlagRecords[actingBattlerWorkIndex].flags_00 &= 0xffffff7fu;
      }
    } else {
      u32 eoff;
      if ((enemyStatusFlagsTable[pending_index - 3].word_00 & 0x80u) != 0u) {
        eoff = (pending_index - 3) * 0x118u;
        counter = &selectionUpperRateState;
        *counter = (u16)(*counter * (damageMultiplierCountTable[eoff] + 1));
        ((u8*)enemyReserveStatusState)[eoff + 0x19] = 0u;
        enemyStatusFlagsTable[actingBattlerWorkIndex - 3].word_00 &= 0xffffff7fu;
      }
    }
  }

  if (battleState == 4u) {
    selectionActionHandlerTable[handlerIndexByState[*(u16*)&battleStateCode]]();
  } else {
    u16 action;
    action = *(u16*)(battleRecordPointerState + 2);
    selectionActionHandlerTable[actionDispatchIndexTable[action >> 8][action & 0xFF]]();
  }

  mode = *(u8*)&damageTargetIndexState;
  if (mode < 3) {
    if ((battleActiveRecordState[mode].flags & 0x10000u) == 0u) {
      goto flags_cleared;
    }
  } else {
    if ((enemyReserveStatusState[mode - 3].flags & 0x10000u) == 0u) {
      goto flags_cleared;
    }
  }
  selectionRecordPointerState.record[2] = 0;
  selectionRecordPointerState.record[3] = 0;
flags_cleared:
  ;

  {
    if (selectionRecordPointerState.record[2] >= 10000) {
      selectionRecordPointerState.record[2] = 9999;
    }
    if (selectionRecordPointerState.record[2] < -9999) {
      selectionRecordPointerState.record[2] = -9999;
    }

    amount = selectionRecordPointerState.record[2];
  }
  if (amount != 0) {
    state = (u8*)&damageTargetIndexState;
    if (*state < 3) {
      u32 party_slot1 = *state;
      u32 party_four1 = party_slot1 << 2;
      if (amount > 0) {
        u16 party_positive1;
        party_positive1 = *(u16*)(partyCurrentHpTable + ((party_four1 + party_slot1) << 6));
        if (amount < (party_positive1 & 0xFFFF)) {
          *(u16*)(partyCurrentHpTable + ((party_four1 + party_slot1) << 6)) = party_positive1 - amount;
        } else {
          byte_limit = *(u8*)(partySpillThresholdTable + *state * 0x140);
          if ((amount - (party_positive1 & 0xFFFF)) < byte_limit) {
            if ((battlerFlagRecords[*state].flags_00 & 1u) == 0u) {
              if ((battlerFlagRecords[*state].flags_00 & 2u) == 0u) {
                battleActiveRecordState[*state].flags |= 4;
              }
            }
          }
          *(u16*)(partyCurrentHpTable + damageTargetIndexState * 0x140) = 0;
        }
      } else {
        u16 party_limit1;
        first_current_value = *(u16*)(partyCurrentHpTable + ((party_four1 + party_slot1) << 6));
        party_limit1 = *(u16*)(partyMaxHpTable + ((party_four1 + party_slot1) << 6));
        if ((first_current_value - amount) < party_limit1) {
          *(u16*)(partyCurrentHpTable + ((party_four1 + party_slot1) << 6)) = first_current_value - amount;
        } else {
          *(u16*)(partyCurrentHpTable + ((party_four1 + party_slot1) << 6)) = party_limit1;
          battleActiveRecordState[*(volatile u8*)state].status |= 5;
          {
            u32 status_slot = *(volatile u8*)state;
            amount = ~battleActiveRecordState[status_slot].status;
            battleActiveRecordState[status_slot].status = ~(amount | 0x10);
          }
        }
      }
    } else {
      u16 enemy_limit1;
      u32 eoff2;
      eoff2 = (*state - 3) * 0x118u;
      first_current_value = *(u16*)(enemyHpTable + eoff2);
      if ((first_current_value & 0xFFFF) == 0xFFFF) {
        goto first_damage_store_done;
      }
      if (amount > 0) {
        if (amount >= (first_current_value & 0xFFFF)) {
          *(u16*)(enemyHpTable + eoff2) = 0;
          goto first_damage_store_done;
        }
      } else {
        enemy_limit1 = *(u16*)(enemyMaxHpTable + eoff2);
        if (((first_current_value & 0xFFFF) - amount) >= enemy_limit1) {
          goto capped_damage1;
        }
      }
      *(u16*)(enemyHpTable + eoff2) = first_current_value - amount;
      goto first_damage_store_done;
    capped_damage1:
      {
        *(u16*)(enemyHpTable + eoff2) = enemy_limit1;
        enemyReserveStatusState[*(volatile u8*)state - 3].status |= 5;
        enemyReserveStatusState[*(volatile u8*)state - 3].status &= ~0x10;
      }
    first_damage_store_done:
      ;
    }
  }

  {
    if (selectionRecordPointerState.record[3] >= 10000) {
      selectionRecordPointerState.record[3] = 9999;
    }
    if (selectionRecordPointerState.record[3] < -9999) {
      selectionRecordPointerState.record[3] = -9999;
    }

    amount = selectionRecordPointerState.record[3];
  }
  if (amount != 0) {
    state = (u8*)&damageTargetIndexState;
    if (*state < 3) {
      u32 party_slot2 = *state;
      u32 party_four2 = party_slot2 << 2;
      if (amount > 0) {
        u16 party_positive2;
        party_positive2 = *(u16*)(partyLearnedLevelTable + ((party_four2 + party_slot2) << 6));
        if (amount < party_positive2) {
          *(u16*)(partyLearnedLevelTable + ((party_four2 + party_slot2) << 6)) = party_positive2 - amount;
        } else {
          *(u16*)(partyLearnedLevelTable + *state * 0x140) = 0;
        }
      } else {
        u16 party_limit2;
        u16 party_negative2;
        party_negative2 = *(u16*)(partyLearnedLevelTable + ((party_four2 + party_slot2) << 6));
        party_limit2 = *(u16*)(partyMaxHealthTable + ((party_four2 + party_slot2) << 6));
        if ((party_negative2 - amount) < party_limit2) {
          *(u16*)(partyLearnedLevelTable + ((party_four2 + party_slot2) << 6)) = party_negative2 - amount;
        } else {
          *(u16*)(partyLearnedLevelTable + ((party_four2 + party_slot2) << 6)) = party_limit2;
          battleActiveRecordState[*(volatile u8*)state].status |= 0xA;
          battleActiveRecordState[*(volatile u8*)state].status &= ~0x20;
        }
      }
    } else {
      u16 enemy_reset2;
      u16 enemy_limit2;
      index = (*state - 3) * 0x118u;
      value = *(u16*)(enemyAuxResourceTable + index);
      if ((value & 0xFFFF) == 0xFFFF) {
        goto second_damage_store_done;
      }
      if (amount > 0) {
        if (amount >= (value & 0xFFFF)) {
          *(u16*)(enemyAuxResourceTable + index) = 0;
          goto second_damage_store_done;
        }
      } else {
        enemy_limit2 = *(u16*)(enemyMaxHpTable + index);
        if (((value & 0xFFFF) - amount) >= enemy_limit2) {
          goto capped_damage2;
        }
      }
      *(u16*)(enemyAuxResourceTable + index) = value - amount;
      goto second_damage_store_done;
    capped_damage2:
      {
        enemy_reset2 = *(u16*)(enemyAuxResetTable + index);
        *(u16*)(enemyAuxResourceTable + index) = enemy_reset2;
        enemyReserveStatusState[*(volatile u8*)state - 3].status |= 0xA;
        enemyReserveStatusState[*(volatile u8*)state - 3].status &= ~0x20;
      }
    second_damage_store_done:
      ;
    }
  }
}
