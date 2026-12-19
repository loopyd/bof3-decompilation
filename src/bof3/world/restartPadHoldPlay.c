#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DB8F0
 * @behavior AREA030 selection-panel step handler, entry 7 of the local
 *           work-record step table 0x801E2268: while the shared pad state
 *           GAME_FRONT_PAD_STATE carries the 0x40 bit it reloads byte 9 of the work
 *           record published at the scratchpad cursor 0x1F800044 from the
 *           halfword at +0x90 of the active 0x98-byte work record
 *           workRecordTable[activeRecordIndexState], otherwise it advances that byte by one;
 *           it then submits the panel pair at y 78, configures the sprite at
 *           0x80 at y 91 with the packed selector from byte 6 of the active record, draws that
 *           record byte together with the countdown through renderSlidingAmountSummary,
 *           and once the countdown equals the record halfword at +0x90 it
 *           plays cue 0x20D while the extraIconFlagState flag byte is set, plays cue
 *           0x102, restarts the countdown at 4 and advances scratch byte 3;
 *           finally it runs advanceFrontWorkSequence and appends the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The two single-access countdown updates read the published scratchpadWorkPointer
 * symbol directly, while the groups that write and then advance the same
 * record keep the reassigned `work` local: the direct reads keep the reload
 * behind the record index arithmetic the original shows, where a pointer
 * local assigned first fills that slot and loses the following load-delay
 * nop.
 */
void restartPadHoldPlay(void) {
  u8* work;

  if (GAME_FRONT_PAD_STATE & 0x40) {
    scratchpadWorkPointer[9] = *(u16*)&workRecordTable[activeRecordIndexState].unk_90[0];
  } else {
    work = scratchpadWorkPointer;
    work[9] = work[9] + 1;
  }
  submitPanelPair(0, 78);
  configureSpriteClut(0x80, 91, workRecordTable[activeRecordIndexState].unk_02[4]);
  renderSlidingAmountSummary(workRecordTable[activeRecordIndexState].unk_02[4], scratchpadWorkPointer[9], 0);
  if (scratchpadWorkPointer[9] == *(u16*)&workRecordTable[activeRecordIndexState].unk_90[0]) {
    if (extraIconFlagState) {
      queueFrontendCue(0x20D);
    }
    queueFrontendCue(0x102);
    work = scratchpadWorkPointer;
    work[9] = 4;
    work = scratchpadWorkPointer;
    work[3]++;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
