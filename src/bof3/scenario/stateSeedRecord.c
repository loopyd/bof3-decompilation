#include "bof3/bof3.h"

extern u16 GAME_FRONT_PAD_STATE;
extern u8 recordTable[];
s32 findFreeRecord(void);

/* @source 0x801F6CA4
 * @behavior If GAME_FRONT_PAD_STATE has mask 0x8 set, calls findFreeRecord.
 * Masks its result to a byte and, unless that byte is 0xFF, marks the selected
 * record at recordTable with stride 0x74, storing 1 at +0 and 0x2F at +5.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedRecord(void) {
  s8* record;
  s32 index;

  if (GAME_FRONT_PAD_STATE & 8) {
    index = findFreeRecord() & 0xFF;
    if (index != 0xFF) {
      record = (s8*)(recordTable + index * 0x74);
      record[0] = 1;
      record[5] = 0x2F;
    }
  }
}
