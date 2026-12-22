#include "bof3/world/area01613_internal.h"
u8* getEquipRecordBase(s32 arg0, u8 arg1); /* @source 0x80165D48 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void startFrontendSession(void); /* @source 0x8015C088 */

extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F2C38
 * @behavior when the shared mode byte at 0x801448EC is 0 it calls the shared
 * startFrontendSession helper, probes the shared scroll pair at 0x80145EC6/0x80145ECA
 * through readMapCellCode, and then either searches the local 0x801F4FC4 table
 * (16 halfwords per entry) for the entry whose key equals the shared
 * 0x80143F10 word and starts the halfword at its 0x80146870 column through
 * startFrontendAction, or scans the four-byte rows at 0x801F4DA0 for the row whose
 * first byte equals 0x80145EC6 and whose second byte equals 0x80145ECA and
 * uses that row's fourth byte to select one of the three five-byte records at
 * 0x801F50E4: the four 0x20-byte records at 0x801490D8 are then each filled
 * with twelve 0x5C bytes when the selected code's flag byte at 0x80144FE4 is
 * clear, or copied from the local 0x801F50F4 table (code 0x16) or from
 * getEquipRecordBase(0, code + 0x38) otherwise, clearing the byte at 0x801490E4
 * plus the record offset, and action (selection + 0x16) is started through
 * startFrontendAction; every path then writes 2 to the shared phase byte at
 * 0x80143BB0 and increments the mode byte; when the shared mode byte is 1 and
 * the phase byte is not 2 it calls the shared releaseFrontendOverlay helper and clears
 * 0x801448EB, the mode byte and 0x801448ED.
 * @status exact
 * @match 100.00
 * @residual none
 */
void loadEquipNameEntries(void) {
  const u8* row;
  const s16* entry;
  u8* codes;
  u8* dst;
  u8* src;
  u8 code;
  s32 index;
  s32 count;
  s32 offset;
  s32 column;
  s32 record_offset;
  s32 i;

  switch (*(s8*)fairyProgress) {
  case 0:
    startFrontendSession();
    code = (u8)readMapCellCode(sharedScrollXState[0], sharedScrollYState);
    if (code == 0xA1) {
      for (index = 0; index < 9; index++) {
        offset = index * 32;
        if (selectionContextSeedState == *(u16*)((u8*)cameraDrawSteps + offset)) {
          break;
        }
      }
      column = scenarioState * 2;
      entry = (const s16*)cameraDrawSteps;
      column = column + (s32)((const u8*)entry + index * 32);
      startFrontendAction(*(const s16*)column);
    } else {
      row = &mapCellOffsetTable[0][0];
      while (1) {
        if (sharedScrollXState[0] == row[0] && sharedScrollXState[2] == row[1]) {
          break;
        }
        row += 4;
      }
      for (index = 0; index < 3; index++) {
        offset = index * 5;
        if (row[3] == entryKindMatchTable[offset]) {
          break;
        }
      }
      count = 1;
      record_offset = 0;
      dst = itemNameStrings;
      codes = &entryCodeStrings[index * 5];
    area01613Record:
      code = *codes;
      if (code == 0xFF) {
        goto area01613RecordsDone;
      }
      if (entryAvailabilityTable[code] != 0) {
        if (code == 0x16) {
          src = stateResolvedAnimMatches;
        } else {
          src = getEquipRecordBase(0, code + 0x38);
        }
        for (i = 0; i < 0xC; i++) {
          dst[i] = src[i];
        }
      } else {
        u8 fill;

        fill = 0x5C;
        i = 0xB;
        do {
          dst[i] = fill;
          i -= 1;
        } while (i >= 0);
      }
      itemNameTerminator[record_offset] = 0;
      record_offset += 0x20;
      dst += 0x20;
      codes += 1;
      count += 1;
      if (count < 5) {
        goto area01613Record;
      }
    area01613RecordsDone:
      startFrontendAction((s16)(index + 0x16));
    }
    D_80143BB0 = 2;
    fairyProgress[0] = fairyProgress[0] + 1;
    break;
  case 1:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress[0] = 0;
    fairySlotIndexState = 0;
    break;
  }
}
