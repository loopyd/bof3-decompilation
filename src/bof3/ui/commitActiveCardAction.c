#include "bof3/bof3.h"

/* Card-id work run of this overlay. */
extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */

/* Record ordinal of this overlay. */
extern u8 D_801DB0B4; /* @source 0x801DB0B4 @kind data */

/* Five-byte-stride active record table base. */
extern u8 D_801457E8[][5]; /* @source 0x801457E8 @kind data */

/* First shared work buffer of the main executable. */
extern u8 itemNameStrings[]; /* @source 0x801490D8 @kind data */

/* Second shared work buffer of the main executable. */
extern u8 sharedTextStrings[]; /* @source 0x801490F8 @kind data */

/* Frontend mode byte of the main executable. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Step group of this overlay. */
extern u8 overlayStepGroupState; /* @source 0x801F294C @kind data */
extern u8 D_801F294D; /* @source 0x801F294D @kind data */
extern u8 D_801F294E; /* @source 0x801F294E @kind data */

/* Action starter of the main executable. */
extern void startFrontendAction(s32 action_id); /* @source 0x80150224 @kind function */

extern u8 findActiveRecordSlot(u8 ordinal);

/* @source 0x801DA8E8
 * @behavior Snapshots the selected active record card run and installs the
 *           dealt run back into that record. In the first descending five-byte
 *           loop it asks findActiveRecordSlot for the record of the ordinal at
 *           0x801DB0B4 and walks the 0x801457E8 + slot * 5 row: while the
 *           record byte is 0xFF and no non-sentinel byte has been seen from the
 *           high end it stores zero into the buffer at 0x801490D8, otherwise it
 *           snapshots that record byte there and marks the rest as kept. It
 *           clears the buffer terminator at 0x801490DD, copies the six-byte
 *           work run at 0x801DB080 into the buffer at 0x801490F8, and in the
 *           third five-byte loop writes the first five bytes of that run back
 *           over the record row, replacing a zero work byte with 0xFF. Action
 *           0xF5 is then started through startFrontendAction, the frontend mode byte
 *           at 0x80143BB0 is latched to 2, and the step group at 0x801F294C is
 *           set to 3 with its bytes 1 and 2 cleared. Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void commitActiveCardAction(void) {
  s32 i;
  u8 trim;

  trim = 0;
  for (i = 4; i >= 0; i--) {
    if (D_801457E8[findActiveRecordSlot(D_801DB0B4)][i] == 0xFF &&
        trim == 0) {
      itemNameStrings[i] = 0;
    } else {
      trim = 1;
      itemNameStrings[i] = D_801457E8[findActiveRecordSlot(D_801DB0B4)][i];
    }
  }
  itemNameStrings[5] = 0;
  for (i = 0; i < 6; i++) {
    sharedTextStrings[i] = D_801DB080[i];
  }
  for (i = 0; i < 5; i++) {
    if (D_801DB080[i] == 0) {
      D_801457E8[findActiveRecordSlot(D_801DB0B4)][i] = 0xFF;
    } else {
      D_801457E8[findActiveRecordSlot(D_801DB0B4)][i] = D_801DB080[i];
    }
  }
  startFrontendAction(0xF5);
  D_80143BB0 = 2;
  overlayStepGroupState = 3;
  D_801F294D = 0;
  D_801F294E = 0;
}
