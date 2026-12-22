#include "bof3/bof3.h"

/* Shared mode byte of the front-end sequence: read as a signed byte by the
 * switch and reloaded as an unsigned byte for the increment. */
extern u8 fairyProgress[]; /* @source 0x801448EC */

/* Shared scroll pair probed through readMapCellCode. */
extern s16 sharedScrollXState[]; /* @source 0x80145EC6 */
extern s16 sharedScrollYState; /* @source 0x80145ECA */

/* Shared key halfword compared against the first halfword of each stride-0x20
 * record in the table at 0x801F5338. */
extern u16 selectionContextSeedState;

/* Stride-0x20 record table of this target's trailing data blob and the signed
 * column byte selecting one halfword of the matched record. */
extern u16 D_801F5338[];
extern s8 scenarioState; /* @source 0x80146870 */

/* Five code bytes selecting the entry-name records; 0xFF terminates early. */
extern u8 D_801F5419[];
/* Twelve-byte local name record used when the code reads 0x16. */
extern u8 D_801F5420[];

/* Shared flag byte per code selecting the copy arm over the fill arm. */
extern u8 entryAvailabilityTable[]; /* @source 0x80144FE4 */

/* Shared name-record buffer and per-record terminator byte. */
extern u8 itemNameStrings[]; /* @source 0x801490D8 */
extern u8 itemNameTerminator[]; /* @source 0x801490E4 */

/* Shared phase byte and companion state bytes. */
extern u8 D_80143BB0;
extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairySlotIndexState; /* @source 0x801448ED */

extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendSession(void); /* @source 0x8015C088 */
void startFrontendAction(s32 arg0); /* @source 0x80150224 */
u8* getEquipRecordBase(s32 arg0, u8 arg1); /* @source 0x80165D48 */

/* @source 0x801F2C38
 * @behavior Steers the overlay through the shared mode byte 0x801448EC. While
 *           it is 0 it starts the shared front-end helper 0x8015C088, probes
 *           the shared scroll pair 0x80145EC6/0x80145ECA through
 *           readMapCellCode, and on a 0xA1 code searches the seven stride-0x20
 *           records at 0x801F5338 for the record whose first halfword equals
 *           0x80143F10 and starts the signed halfword at its 0x80146870 column
 *           through startFrontendAction. Otherwise it walks the five code bytes at
 *           0x801F5419: a 0xFF code ends the run; a nonzero flag byte at
 *           0x80144FE4 for the code copies twelve bytes into the matching
 *           0x20-byte record of 0x801490D8 from the local 0x801F5420 table for
 *           code 0x16 or from getEquipRecordBase(0, code + 0x38) otherwise, while a
 *           zero flag fills those twelve bytes with 0x5C, and each walked
 *           record clears the byte at 0x801490E4 plus its offset; after the
 *           loop startFrontendAction starts action 0x16. Every mode-0 path then writes
 *           2 to the shared phase byte 0x80143BB0 and increments the mode byte.
 *           While the mode byte is 1 and the phase byte is not 2 it calls the
 *           shared releaseFrontendOverlay helper and clears 0x801448EB, the mode byte and
 *           0x801448ED. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The reviewed exact siblings loadEquipNameEntries (world00/area016/13) and
 * selectPositionRequest (world01/area045/13 and world03/area115/13) share the
 * same dispatch skeleton, the same 0x801448EC mode switch and the same release
 * tail, but their non-0xA1 arm scans a row table and a three-entry record table
 * and starts selection + 0x16, while this span reads the five code bytes
 * directly at 0x801F5419 and starts the constant action 0x16, so their
 * statement order and declaration style seeded this body with this payload's
 * own literals, table names and bounds written from the original bytes. One
 * shared index/offset pair for both arms kept the lookup-branch index in a
 * saved register and measured 122 of 137 instructions; splitting the
 * lookup-branch locals from the record-walk locals measured exact.
 */
void loadEquipNameEntries(void) {
  const s16* entry;
  u8* dst;
  u8* src;
  u8 code;
  u8 fill;
  s32 index;
  s32 offset;
  s32 count;
  s32 record_offset;
  s32 column;
  s32 i;

  switch (*(s8*)fairyProgress) {
  case 0:
    startFrontendSession();
    code = (u8)readMapCellCode(sharedScrollXState[0], sharedScrollYState);
    if (code == 0xA1) {
      for (index = 0; index < 7; index++) {
        offset = index * 32;
        if (selectionContextSeedState == *(u16*)((u8*)D_801F5338 + offset)) {
          break;
        }
      }
      column = scenarioState * 2;
      entry = (const s16*)D_801F5338;
      column = column + (s32)((const u8*)entry + index * 32);
      startFrontendAction(*(const s16*)column);
    } else {
      fill = 0x5C;
      record_offset = 0;
      count = 0;
      dst = itemNameStrings;
      while (record_offset < 0xA0) {
        code = D_801F5419[count];
        if (code == 0xFF) {
          break;
        }
        if (entryAvailabilityTable[code] != 0) {
          if (code == 0x16) {
            src = D_801F5420;
          } else {
            src = getEquipRecordBase(0, code + 0x38);
          }
          for (i = 0; i < 0xC; i++) {
            dst[i] = src[i];
          }
        } else {
          i = 0xB;
          do {
            dst[i] = fill;
            i -= 1;
          } while (i >= 0);
        }
        itemNameTerminator[record_offset] = 0;
        record_offset += 0x20;
        count += 1;
        dst += 0x20;
      }
      startFrontendAction(0x16);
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
