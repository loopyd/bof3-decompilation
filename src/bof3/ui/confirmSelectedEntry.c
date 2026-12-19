#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D3A24
 * @behavior when the phase byte D_80143BB0 is not 2, reads the record byte
 *           selected by the entryCursorStepState step through characterIndexTable and compares the
 *           owner byte of that 164-byte record in masterRecordOwnerTable with masterIndex:
 *           when they differ nothing is started. Otherwise the difference
 *           between the record's byte +6 and its byte +0x84 selects the master
 *           confirmation path keyed by the owner byte: 0xB, 0xD and 0xE set bit
 *           3, 4 or 5 of D_80144F59 and 0xC additionally tests the flag 0x6C of
 *           the flag bank at masterIndex + 0x63B through testSharedFlagBit, runs the
 *           addGroupedEntryQuantity gate and sets that flag through setSharedFlagBit; each
 *           of those paths only copies the record's five-byte prefix into the
 *           shared work buffer once the difference reaches three. Every other
 *           owner byte scans the twelve-byte per-master descriptor at
 *           masterGateLimitTable, whose six (limit, gate bit) pairs are tested in order:
 *           the first pair whose limit the difference does not fall short of,
 *           whose bit is clear in the masterIndex + 0x693 gate table and which
 *           checkAbilityGrant confirms copies the same five-byte prefix, fills the
 *           sharedTextStrings name buffer from the abilityRecordTable ability record selected
 *           by the gate byte and sets that gate bit. Whenever one of those paths
 *           ran, the selected master's +0xE action is started through
 *           startFrontendAction and the phase byte is written as 2; the handler index
 *           handlerIndexState is advanced either way.
 * Residual: the gate-scan loop keeps the masterGateLimitTable and masterGateBitTable table bases
 *           in two extra callee-saved registers where the original
 *           re-materializes %hi/%lo per access; that also shifts the remaining
 *           callee-saved assignments and commutes the index add the other way.
 *           The head, the four confirmation paths and the tail match
 *           instruction for instruction.
 * @status partial
 * @match 83.03
 * @residual address materialization and commutative add order in the gate-scan loop
 */
void confirmSelectedEntry(void) {
  u8* master;
  u8* state;
  u32* gates;
  u8 flag;
  u8 index;
  u8 owner;
  u8 diff;
  s32 record_offset;
  s32 offset;
  s32 cell;
  s32 i;

  flag = 0;
  if (D_80143BB0 == 2) {
    return;
  }
  /* masterIndex is the leading byte of the shared progress block: its
   * per-master flag bank sits 0x63B bytes above it and its gate bit table
   * 0x693. */
  master = &masterIndex;
  offset = entryCursorStepState * 0x140;
  index = characterIndexTable[offset];
  record_offset = index * 164;
  owner = masterRecordOwnerTable[record_offset];
  if (owner != *master) {
    goto done;
  }
  diff = characterRecordTable[record_offset + 6] - characterRecordTable[record_offset + 0x84];

  switch (owner) {
    case 0xB:
      if (diff < 3) {
        goto done;
      }
      if (D_80144F59 & 8) {
        goto done;
      }
      D_80144F59 = D_80144F59 | 8;
      copySelectedPrefixBuffer(characterIndexTable[offset]);
      flag = 1;
      break;
    case 0xC:
      if (diff < 3) {
        goto done;
      }
      if (testSharedFlagBit((u32)(master + 0x63B), 0x6C) != 0) {
        goto done;
      }
      if (addGroupedEntryQuantity(3, 0x16, 1, 0) == 0) {
        goto done;
      }
      setSharedFlagBit(master + 0x63B, 0x6C);
      copySelectedPrefixBuffer(characterIndexTable[entryCursorStepState * 0x140]);
      flag = 1;
      break;
    case 0xD:
      if (diff < 3) {
        goto done;
      }
      if (D_80144F59 & 0x10) {
        goto done;
      }
      D_80144F59 = D_80144F59 | 0x10;
      copySelectedPrefixBuffer(characterIndexTable[offset]);
      flag = 1;
      break;
    case 0xE:
      if (diff < 3) {
        goto done;
      }
      if (D_80144F59 & 0x20) {
        goto done;
      }
      D_80144F59 = D_80144F59 | 0x20;
      copySelectedPrefixBuffer(characterIndexTable[offset]);
      flag = 1;
      break;
    default:
      state = &masterIndex;
      gates = (u32*)(state + 0x693);
      for (cell = 0; cell < 0xC; cell += 2) {
        if (diff < masterGateLimitTable[cell + *state * 0xC]) {
          continue;
        }
        if ((gates[masterGateBitTable[cell + *state * 0xC] >> 5] &
             (1 << (masterGateBitTable[cell + *state * 0xC] & 0x1F))) != 0) {
          continue;
        }
        offset = entryCursorStepState * 0x140;
        if (checkAbilityGrant(masterGateBitTable[cell + *state * 0xC],
                          characterIndexTable[offset], 0, 0) == 0) {
          continue;
        }
        offset = entryCursorStepState * 0x140;
        copySelectedPrefixBuffer(characterIndexTable[offset]);
        for (i = 0; i < 0xC; i++) {
          sharedTextStrings[i] = abilityRecordTable[masterGateBitTable[cell + *state * 0xC] * 20 + i];
        }
        sharedTextStrings[0xC] = 0;
        gates[masterGateBitTable[cell + *state * 0xC] >> 5] =
            gates[masterGateBitTable[cell + *state * 0xC] >> 5] |
            (1 << (masterGateBitTable[cell + *state * 0xC] & 0x1F));
        flag = 1;
        break;
      }
      break;
  }

done:
  if (flag != 0) {
    startFrontendAction((s16)(masterActionBaseTable[masterIndex] + 0xE));
    D_80143BB0 = 2;
  }
  handlerIndexState = handlerIndexState + 1;
}
