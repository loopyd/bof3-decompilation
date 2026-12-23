#include "bof3/battle/battle03_internal.h"

extern int rand(void);
/* @behavior Clears target bit 0x10 and returns zero when an attacker status
 * roll or threshold roll negates damage. Otherwise returns the signed damage.
 * @source 0x801DC73C
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 resolveDamageNegation(s16 amount, u32 attacker, u32 target) {
  u32 enemyIndex;
  s16 damage = amount;
  u32 slot = target;
  u32 attackerFlag;
  s32 threshold;

  if ((BATTLE_GLOBAL_HALF_62E8 & 0x80u) != 0u) {
    return (u32)(s32)amount;
  }

  attacker &= 0xffu;
  if (attacker >= 3u) {
    goto enemy;
  }
  attackerFlag = partyWorkRecordTable[attacker].unk_80 & 8u;

test:
  if (attackerFlag == 0u) {
    goto threshold;
  }
  if ((rand() & 2u) == 0u) {
    goto threshold;
  }
  goto clear_flag;

enemy:
  enemyIndex = attacker - 3u;
  attackerFlag = enemyReserveRecordsTable[enemyIndex].unk_82 & 8u;
  goto test;

threshold:
  threshold = damageNegationThresholdState;
  if (threshold >= (rand() % 100)) {
    goto clear_flag;
  }
  return (u32)(s32)damage;

clear_flag:
  partyWorkRecordTable[slot & 0xffu].unk_120 &= 0xefu;
  return 0u;
}
