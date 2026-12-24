#include "bof3/battle/battle03_internal.h"

extern int rand(void);

/* Eight-byte percent band the body copies into its own frame from the overlay's
 * leading header bytes: four 0x32 entries, three 0x3C and one 0x46. */
typedef struct Battle03DamageBand {
  u8 percent[8];
} Battle03DamageBand;

extern const Battle03DamageBand D_801D0C7C; /* @source 0x801D0C7C @kind table */
/* Defence accumulator the attacker guard scale feeds. */
extern u16 defenseAccumulatorState; /* @source 0x801EC30C @kind data */
/* Kind records selected by the attacker's kind byte, 0x18-byte stride; the body
 * stores the selected record's leading byte into the scratchpad. */
extern u8 battlerKindMaskTable[]; /* @source 0x801C90EB @kind data */
/* Shared status halfword whose 0x40 and 0x20 bits record the target gates this
 * body applies. */
extern u16 targetStatusGateState; /* @source 0x801463DA @kind data */

extern u32 resolveEnemyTargetDamage(s16 damage, u8 attacker,
                                                u8 target);

/* @source 0x801DC044
 * @behavior Resolves the damage amount one attacker deals to one target. It
 *   first seeds the scratchpad damage-kind halfword 0x1F800000: with the
 *   caller's own kind mask when that mask is not 0xFFFF, otherwise, for a party
 *   attacker, with the leading byte of the 0x18-byte kind record selected by
 *   the attacker's own kind byte, and with zero for an enemy attacker. When the
 *   attacker's +0x128 flag word carries bit 0x40 it then scales the defence
 *   accumulator 0x801EC30C by the attacker's guard byte +0x138 (adding half of
 *   the product for a party attacker, storing only half of it for an enemy
 *   attacker), clears that guard byte and clears the flag. The base amount
 *   comes from mathBaseDamageAmount with the zero damage mode; a party attacker then
 *   doubles it when its kind byte is 0x13, 0x17 or 0x33 and the enemy target's
 *   kind byte +0x7D is 4, and again when its kind byte is 0x16, 0x35 or 0x40
 *   and that byte is 1. The target's status halfword (local +0x80, enemy +0x82)
 *   drives the remaining gates: while either of bits 0x40 and 0x20 is set it
 *   raises the matching bit of 0x801463DA, clears the target's guard bits
 *   through stateClearStatusBits and zeroes the target's +0x121/+0xFD byte, and bit
 *   0x04 as well as both of those arms raise a zero amount to one; with none of
 *   bits 0x64 set the amount instead passes through resolveDamageNegation for a party
 *   target or resolveEnemyTargetDamage for an enemy target. A
 *   target guard byte carrying bit 0x02 rolls the frame band by rand() % 8 and
 *   keeps rand()'s percentage of the amount. While 0x801462E8 carries bit 0x80
 *   the amount grows to twice itself plus a quarter of the second
 *   mathBaseDamageAmount answer (mode 1). A party target subtracts a quarter of itself
 *   while 0x80144F58 reads 2, and target status bit 0x80 subtracts the same
 *   quarter; bits 0x60 and the full-damage flag each raise a zero amount to
 *   one. Finally the target's guard word at +0x124 (party) or +0x100 (enemy)
 *   zeroes the amount on bit 0x10000, and the result is clamped to 9999 and
 *   -9999 and returned sign-extended.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 resolveBattlerDamageAmount(u8 attacker, u8 target, u16 kind_mask) {
  Battle03DamageBand band;
  s16 damage;
  u16 status;
  u8 guard;
  u8 kind;
  unsigned int battlerIndex;
  unsigned int actor;

  band = D_801D0C7C;
  if (kind_mask == 0xffffu) {
    if (attacker < 3u) {
      scratchpadTypeFlagsTable = battlerKindMaskTable[partyWorkRecordTable[attacker].unk_82 *
                              0x18];
    } else {
      scratchpadTypeFlagsTable = 0;
    }
    actor = attacker;
  } else {
    actor = attacker;
    scratchpadTypeFlagsTable = kind_mask;
  }

  if (actor < 3u) {
    battlerIndex = attacker;
    if ((battlerFlagRecords[actor].flags_00 & 0x40u) != 0u) {
      u16* acc = &defenseAccumulatorState;
      *acc += *acc * partyWorkRecordTable[actor].unk_138 / 2;
      battlerFlagRecords[actor].flags_00 &= 0xffffffbfu;
      partyWorkRecordTable[actor].unk_138 = 0;
    }
  } else {
    battlerIndex = attacker;
    if ((enemyStatusFlagsTable[actor - 3u].word_00 & 0x40u) != 0u) {
      u16* acc = &defenseAccumulatorState;
      *acc = *acc * enemyReserveRecordsTable[actor - 3u].unk_114 / 2;
      enemyStatusFlagsTable[actor - 3u].word_00 &= 0xffffffbfu;
      enemyReserveRecordsTable[actor - 3u].unk_114 = 0;
    }
  }

  damage = mathBaseDamageAmount(battlerIndex, target, 0);

  if (battlerIndex < 3u) {
    if (target >= 3u) {
      kind = partyWorkRecordTable[battlerIndex].unk_82;
      if ((kind == 0x13u) || (kind == 0x17u) || (kind == 0x33u)) {
        if (enemyReserveRecordsTable[target - 3u].unk_7d == 4u) {
          damage = damage * 2;
        }
      }
      kind = partyWorkRecordTable[attacker].unk_82;
      if ((kind == 0x16u) || (kind == 0x35u) || (kind == 0x40u)) {
        if (enemyReserveRecordsTable[target - 3u].unk_7d == 1u) {
          damage = damage * 2;
        }
      }
    }
  }

  if (target < 3u) {
    status = partyWorkRecordTable[target].unk_80;
    guard = *(u8*)&partyWorkRecordTable[target].unk_124;
  } else {
    int slot = target - 3;
    status = enemyReserveRecordsTable[slot].unk_82;
    guard = *(u8*)&enemyReserveRecordsTable[slot].unk_100;
  }

  if ((status & 0x64u) != 0u) {
    if ((status & 0x40u) != 0u) {
      u16* gate = &targetStatusGateState;
      *gate |= 0x40u;
      if (target < 3u) {
        battlerIndex = target;
        stateClearStatusBits(partyWorkRecordTable[battlerIndex].unk_05, 0x40u);
        partyWorkRecordTable[battlerIndex].unk_121 = 0;
      } else {
        stateClearStatusBits(enemyReserveRecordsTable[target - 3u].unk_05, 0x40u);
        enemyReserveRecordsTable[target - 3u].unk_fd = 0;
      }
      if (damage == 0) {
        damage = 1;
      }
    }
    if ((status & 0x20u) != 0u) {
      u16* gate = &targetStatusGateState;
      *gate |= 0x20u;
      if (target < 3u) {
        battlerIndex = target;
        stateClearStatusBits(partyWorkRecordTable[battlerIndex].unk_05, 0x20u);
        partyWorkRecordTable[battlerIndex].unk_121 = 0;
      } else {
        stateClearStatusBits(enemyReserveRecordsTable[target - 3u].unk_05, 0x20u);
        enemyReserveRecordsTable[target - 3u].unk_fd = 0;
      }
      if (damage == 0) {
        damage = 1;
      }
    }
    if (((status & 0x04u) != 0u) && (damage == 0)) {
      damage = 1;
    }
  } else {
    if (target < 3u) {
      damage = resolveDamageNegation(damage, attacker, target);
    } else {
      damage = resolveEnemyTargetDamage(damage, attacker, target);
    }
  }

  if ((guard & 0x02u) != 0u) {
    damage = damage * band.percent[rand() % 8] / 100;
  }

  if ((BATTLE_GLOBAL_HALF_62E8 & 0x80u) != 0u) {
    damage = damage * 2 + (s16)mathBaseDamageAmount(attacker, target, 1) / 4;
  }

  if ((target < 3u) && (PSX_REF(u8, 0x80144f58u) == 2u)) {
    damage -= damage >> 2;
  }
  if ((status & 0x80u) != 0u) {
    damage -= damage >> 2;
  }
  if (((status & 0x60u) != 0u) && (damage == 0)) {
    damage = 1;
  }
  if (((BATTLE_GLOBAL_HALF_62E8 & 0x80u) != 0u) && (damage == 0)) {
    damage = 1;
  }

  if (target < 3u) {
    if ((partyWorkRecordTable[target].unk_124 & 0x10000u) != 0u) {
      damage = 0;
    }
  } else {
    if ((enemyReserveRecordsTable[target - 3u].unk_100 & 0x10000u) != 0u) {
      damage = 0;
    }
  }
  if (damage >= 10000) {
    damage = 9999;
  }
  if (damage < -9999) {
    damage = -9999;
  }
  return damage;
}
