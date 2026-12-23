#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A3F28
 * @behavior Raises bit 0x2000 of the battle global halfword localReadyFlags, then
 *   marks flag 0x200 of the active battler's record (0x140-stride local-work
 *   record above 0x80145FB0 for index bytes below three, 0x118-stride
 *   enemy-work record above 0x801EB72C otherwise) and clears status bit 0 of
 *   the same record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRefreshFlagStatus(void) {
  volatile u16 *flags;
  u16 value;
  u32 index;
  volatile void *cell;

  flags = &localReadyFlags;
  value = *flags;
  cell = &damageTargetIndexState;
  index = *(u8 *)cell;
  cell = flags;
  *(volatile u16 *)cell = value | 0x2000;
  if (index < 3) {
    u32 *recordFlags = &battleActiveRecordState[index].flags;
    *recordFlags = battleActiveRecordState[index].flags | 0x200;
    battleActiveRecordState[*(u8 *)&damageTargetIndexState].status &= 0xFE;
  } else {
    u32 reserve = index - 3;
    u32 *recordFlags = &enemyReserveStatusState[reserve].flags;
    *recordFlags = enemyReserveStatusState[reserve].flags | 0x200;
    enemyReserveStatusState[*(u8 *)&damageTargetIndexState - 3].status &= 0xFE;
  }
}
