#include "bof3/battle/battle03_internal.h"

/* Cells of the shared main executable that only this body reaches, so each
 * keeps the fixed address the original spells with its own lui/addu pair. */
extern u8 battleActiveRecordState[]; /* @source 0x80145FB0 @kind unknown */
extern u8 battlerKindTable[]; /* @source 0x80145F12 @kind unknown */
extern u8 enemyHpTable[]; /* @source 0x801EB6C4 @kind unknown */
extern u8 enemyMaxHpTable[]; /* @source 0x801EB6D0 @kind unknown */
extern u8 enemyReserveStatusState[]; /* @source 0x801EB72C @kind unknown */
extern u8 enemyGuardFlagsTable[]; /* @source 0x801EB730 @kind unknown */
extern u8 D_801EB075[]; /* @source 0x801EB075 @kind unknown */

/* @source 0x801DBB78
 * @behavior Applies the damage one attacker deals to one target battler and
 *   returns the amount. It first marks the target status byte 0x11 (the
 *   battleActiveRecordState record byte below three, the enemyReserveStatusState enemy byte at or above
 *   three), then resolves the amount through resolveBattlerDamageAmount with
 *   the 0xFFFF kind mask. While the target flag word carries 0x100 the amount
 *   becomes the target current HP halfword (partyCurrentHpTable for a party target; for
 *   an enemy target the enemyHpTable halfword, but only while that halfword is at
 *   most 0x7FFF), the 0x1E event row is queued
 *   with 0x801EB075, 0x801483C3 is raised and 0x100 is cleared. A positive
 *   amount subtracts from the HP halfword; a party target whose shortfall
 *   stays under the partySpillThresholdTable threshold byte and whose battlerFlagRecords word holds
 *   neither bit 1 nor 2 also raises bit 4 of battlerGuardFlagTable, and the HP halfword is
 *   zeroed either way, while an enemy halfword simply zeroes. A non-positive
 *   amount adds to the HP halfword clamped at the target maximum (partyMaxHpTable
 *   for a party target, enemyMaxHpTable for an enemy) with status bit 4 raised on
 *   the clamp. A party attacker whose characterIndexTable byte reads 5 and whose
 *   battlerKindTable kind byte is 0x4A, 0x4C or 0x4F then rolls func_800A3DF8 and,
 *   on a zero result, applies the matching 0x40, 0x8 or 0x20 mask to the
 *   target through func_800A31E0.
 * @status exact
 * @match 100.00
 * @residual none
 */
s16 stateResolvedDamageTarget(u8 attacker, u8 target) {
  u32 offset;
  u32 enemy_init;
  s32 amount;
  u16 hp;
  u16 limit;
  u32 flags;
  u8 threshold;

  if (target < 3u) {
    battleActiveRecordState[target * 0x140] = 0x11;
  } else {
    enemy_init = (target - 3) * 0x118;
    enemyReserveStatusState[enemy_init] = 0x11;
  }

  amount = (s16)resolveBattlerDamageAmount(attacker, target, 0xffffu);

  if (target < 3u) {
    offset = target * 0x140;
    if ((battlerGuardFlagTable[target].flags_00 & 0x100u) != 0u) {
      amount = *(u16 *)(partyCurrentHpTable + offset);
      setupEventDispatchSlot(1u, 0u, 0u, 0x1eu, (u32)D_801EB075);
      battleEffectModeState = 1;
      battlerGuardFlagTable[target].flags_00 &= ~0x100u;
    }
    if (amount > 0) {
      hp = *(u16 *)(partyCurrentHpTable + offset);
      if (amount < (hp & 0xFFFF)) {
        *(u16 *)(partyCurrentHpTable + offset) = hp - amount;
      } else {
        threshold = partySpillThresholdTable[offset];
        if ((amount - (hp & 0xFFFF)) < threshold) {
          flags = battlerFlagRecords[target].flags_00;
          if ((flags & 1u) == 0u) {
            if ((flags & 2u) == 0u) {
              battlerGuardFlagTable[target].flags_00 |= 4u;
            }
          }
        }
        *(u16 *)(partyCurrentHpTable + target * 0x140) = 0;
      }
    } else {
      hp = *(u16 *)(partyCurrentHpTable + offset);
      limit = *(u16 *)(partyMaxHpTable + offset);
      if ((hp - amount) < limit) {
        *(u16 *)(partyCurrentHpTable + offset) = hp - amount;
      } else {
        *(u16 *)(partyCurrentHpTable + offset) = limit;
        battleActiveRecordState[offset] |= 4;
      }
    }
  } else {
    u16 ehp;
    u32 doff;

    offset = (target - 3) * 0x118;
    ehp = *(u16 *)(enemyHpTable + offset);
    if (ehp == 0xffffu) {
      goto damage_applied;
    }
    if ((*(u32 *)(enemyGuardFlagsTable + offset) & 0x100u) != 0u) {
      if (!(0x7fffu < ehp)) {
        amount = ehp;
        setupEventDispatchSlot(1u, 0u, 0u, 0x1eu, (u32)D_801EB075);
        battleEffectModeState = 1;
        *(u32 *)(enemyGuardFlagsTable + offset) &= ~0x100u;
      }
    }
    if (amount > 0) {
      doff = (target - 3) * 0x118;
      ehp = *(u16 *)(enemyHpTable + doff);
      if (amount < ehp) {
        *(u16 *)(enemyHpTable + doff) = ehp - amount;
      } else {
        *(u16 *)(enemyHpTable + doff) = 0;
      }
    } else {
      u16 hlim;

      doff = (target - 3) * 0x118;
      ehp = *(u16 *)(enemyHpTable + doff);
      hlim = *(u16 *)(enemyMaxHpTable + doff);
      if ((ehp - amount) < hlim) {
        *(u16 *)(enemyHpTable + doff) = ehp - amount;
      } else {
        *(u16 *)(enemyHpTable + doff) = hlim;
        enemyReserveStatusState[doff] |= 4;
      }
    }
  }

damage_applied:
  if (attacker < 3u) {
    if ((characterIndexTable[attacker * 0x140] == 5u) && (amount != 0)) {
      if (battlerKindTable[attacker * 0x140] == 0x4au) {
        if (func_800A3DF8(attacker, target) == 0u) {
          func_800A31E0(target, 0x40u);
        }
      }
      if (battlerKindTable[attacker * 0x140] == 0x4cu) {
        if (func_800A3DF8(attacker, target) == 0u) {
          func_800A31E0(target, 0x8u);
        }
      }
      if (battlerKindTable[attacker * 0x140] == 0x4fu) {
        if (func_800A3DF8(attacker, target) == 0u) {
          func_800A31E0(target, 0x20u);
        }
      }
    }
  }

  return (s16)amount;
}
