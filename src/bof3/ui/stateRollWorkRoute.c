#include "bof3/ui/game00_internal.h"

/* @behavior Work-state handler slot 0 rolls a four-bit value, restores the
 * palette unless work byte 0x07 has bit 3 set, and sets world flag 0x100.
 * On setting bit 7 of work byte 0x94 for the first time, rolls 4-6 select
 * handler 1 and roll 7 selects handler 2. Both routes pass the work-area
 * record index to func_801ADCF4. Other rolls and repeat visits select
 * handler 3, with the roll choosing the argument to func_801ADAC0.
 * @source 0x801ACF2C
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRollWorkRoute(void) {
  u8 roll;

  roll = rand() & 0xF;
  if ((g_game_work->unk_07 & 8) == 0) {
    selectRouteResource((recordGameModeTable[0].field_00 ^ 4) & 7);
  }
  D_80146258 |= 0x100;
  if ((workRecordCursorState[0x94] & 0x80) == 0) {
    workRecordCursorState[0x94] |= 0x80;
    switch (roll) {
    case 0:
    case 1:
    case 2:
    case 3:
      func_801ADAC0(1);
      g_game_work->field_04 = 3;
      break;
    case 4:
    case 5:
    case 6:
      func_801ADAC0(1);
      func_8016666C(2, 0);
      func_801ADCF4((u8)((struct GameWorkArea*)workRecordCursorState - workRecordTable));
      g_game_work->field_04 = 1;
      break;
    case 7:
      func_801ADAC0(1);
      func_8016666C(5, 0);
      func_801ADCF4((u8)((struct GameWorkArea*)workRecordCursorState - workRecordTable));
      g_game_work->field_04 = 2;
      break;
    default:
      func_801ADAC0(3);
      g_game_work->field_04 = 3;
      break;
    }
  } else {
    if (roll >= 8) {
      func_801ADAC0(1);
    } else {
      func_801ADAC0(3);
    }
    g_game_work->field_04 = 3;
  }
}
