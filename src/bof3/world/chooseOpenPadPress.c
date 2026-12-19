#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DBBAC
 * @behavior AREA030 panel step, entry 9 of the local work-record step table 0x801E2268:
 * submits the panel pair at y 78, configures the sprite at 0x80 at y 91 with
 * the packed selector from byte 6 of the active 0x98-byte work record
 * workRecordTable[activeRecordIndexState], draws that record byte together with the record byte
 * at +0x90 through renderSlidingAmountSummary,
 * draws the icon row at (176, 156) through
 * renderSummaryThresholdIcons and the extra icon
 * through renderExtraIconEnabled. While
 * the shared pad mask GAME_FRONT_PAD_STATE/0x50 is set it clears the extra-icon flag
 * extraIconFlagState and scratch byte 0xB, then picks the panel open state: record
 * byte 6 equal to 0x16 arms byte 9 with 4 and stores 1 in byte 0xB, a zero
 * result from addGroupedEntryQuantity(0, byte 6 + 0x38, 1, 0) arms byte 9 with
 * 4 and stores 2 in byte 0xB, and a nonzero result advances dispatch byte 3 to
 * 0x0E; it then plays cue 0x102 and increments that dispatch byte. Finally it
 * runs advanceFrontWorkSequence and appends the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Three shapes carry the measurement. The record byte 6 read is one u8 local
 * consumed twice: the zero-extended comparison copy feeds the 0x16 test while
 * the original value stays in the argument register for the gate call. The
 * scratch cursor read that clears byte 0xB is its own pointer local, because a
 * single cursor variable for the whole pad block allocates that early group to
 * the register the later arms need. The 0x0D dispatch store reads the
 * fixed-address scratch view rather than that pointer local so the constant load
 * stays in the delay slot of the gate branch, ahead of the cursor load.
 */
void chooseOpenPadPress(void) {
  u8* work;
  u8* cursor;
  u8 recordId;

  WORLD00_AREA030_DRAW_PANEL_ROW(156);
  renderExtraIconEnabled();
  if ((GAME_FRONT_PAD_STATE & 0x50) != 0) {
    cursor = scratchpadWorkPointer;
    extraIconFlagState = 0;
    cursor[0xB] = 0;
    recordId = workRecordTable[activeRecordIndexState].unk_02[4];
    if (recordId == 0x16) {
      work = scratchpadWorkPointer;
      work[9] = 4;
      work = scratchpadWorkPointer;
      work[0xB] = 1;
    } else if (addGroupedEntryQuantity(0, recordId + 0x38, 1, 0) == 0) {
      work = scratchpadWorkPointer;
      work[9] = 4;
      work = scratchpadWorkPointer;
      work[0xB] = 2;
    } else {
      WORLD00_AREA030_SCRATCH_PTR[3] = 0x0D;
    }
    queueFrontendCue(0x102);
    work = scratchpadWorkPointer;
    work[3]++;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
