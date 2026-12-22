#include "bof3/battle/battle03_internal.h"

void clearBattleRecordPrefix(void); /* @source 0x800ACF80 @kind data */

/* Byte +0x07 and byte +0x1A of the 0xA4-byte field records at characterRecordTable, plus
 * the shared battle-reset bytes 0x801462E3/0x801462E4 and the sub-state word
 * 0x80143B92 that config/targets/shared/symbols.txt already maps. The record
 * cells join the flat-symbol family this target reaches with
 * `lui $at,%hi(X)` + `addu at,at,index*0xA4` + `%lo(X)(at)`. */
extern u8  fieldRecordFlagTable[]; /* @source 0x8014496F @kind data */
extern u8  D_80144982[]; /* @source 0x80144982 @kind data */
extern u16 frontPhaseIndexState;   /* @source 0x80143B92 @kind unknown */
extern u8  D_801462E3;   /* @source 0x801462E3 @kind unknown */
extern u8  D_801462E4;   /* @source 0x801462E4 @kind unknown */

/* @source 0x801D7350
 * @behavior Third handler of the battlerSnapshotHandlers state table: resets the eight enemy
 *   work records (clearBattleRecordPrefix) and the queued-slot key bytes (resetAllQueuedSlots),
 *   then initializes the 0xA4-byte field record of each active local work
 *   record -- active meaning bit 0x4000 of its +0x80 halfword (partyStatusFlagsTable), with
 *   the field record selected by byte +0x13C (characterIndexTable). Initializing sets
 *   halfword +0x14 and byte +0x18 to 1, advances the +0x1A counter while it
 *   stays below 5, clears bit 0x4000 of halfword +0x0C and bit 0x02 of byte
 *   +0x07, and rebuilds the record through rebuildFieldRecord. After the loop it
 *   copies the templates into the local work records (copyLocalTemplates),
 *   clears the pending bytes 0x80146329 and 0x801462E0..0x801462E4, and
 *   advances the shared sub-state word 0x80143B92 -- the same six clears that
 *   precede the frontPhaseIndexState advance in emi/etc/game/00 completeFrontRouteOperation.
 * @status partial
 * @match 95.92
 * @residual 94/98 instructions at 392 versus 388 bytes. The final record-address
 *   addition precedes the flag updates instead of filling the rebuildFieldRecord
 *   delay slot, leaving one extra nop and shifting two branch targets.
 */
void setupBattlerFieldRecords(void) {
  u16* substate;
  u16  state;
  u8   index;

  clearBattleRecordPrefix();
  /* Keep this initialization in its own operation scope so it remains before
   * the queued-slot reset during scheduling. */
  do {
    index = 0;
  } while (0);
  resetAllQueuedSlots();
  if (localBattlerCount != 0) {
    do {
      u32 work_offset;
      u32 record_offset;
      u8  counter;
      u16 flags;
      u8  mark;

      work_offset = (u32)index * 0x140;
      if ((*(volatile u16*)&partyStatusFlagsTable[work_offset] & 0x4000u) != 0u) {
        record_offset = (u32)characterIndexTable[work_offset] * 0xa4;
        counter = D_80144982[record_offset];
        *(volatile u16*)&characterRecordHpTable[record_offset] = 1;
        characterThresholdTable[record_offset] = 1;
        if (counter < 5u) {
          D_80144982[record_offset] = counter + 1;
        }
        flags = *(volatile u16*)&inputRecordFlagTable[record_offset];
        mark = fieldRecordFlagTable[record_offset];
        *(volatile u16*)&inputRecordFlagTable[record_offset] = flags & 0xBFFFu;
        fieldRecordFlagTable[record_offset] = mark & 0xFBu;
        record_offset = (u32)((u8*)characterRecordTable + record_offset);
        rebuildFieldRecord(record_offset);
      }
      index += 1u;
    } while (index < localBattlerCount);
  }
  copyLocalTemplates();
  substate = &frontPhaseIndexState;
  state = *substate;
  D_80146329 = 0;
  D_801462E0 = 0;
  D_801462E1[0] = 0;
  battleDispatchStep = 0;
  D_801462E3 = 0;
  D_801462E4 = 0;
  *substate = state + 1;
}
