#include "bof3/bof3.h"

/* Shared secondary scene state byte: the sequence step this body advances.
 * @source 0x80146875 @kind unknown
 */
extern u8 D_80146875;
/* Shared primary scene state byte: the table index that reaches this word.
 * @source 0x80146874 @kind unknown
 */
extern u8 D_80146874;
/* Shared front-end progress byte gating every state below.
 * @source 0x80146864 @kind unknown
 */
extern u8 g_ScenarioProgress;
/* First of the shared bytes the reset tail clears.
 * @source 0x80146865 @kind unknown
 */
extern u8 scenarioWindowState;
/* Shared scenario flag word the arms below set bits of.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;
/* Shared front-end phase byte: 2 means the front end already owns the frame.
 * @source 0x80143BB0 @kind unknown
 */
extern u8 D_80143BB0;
/* Shared selection counter of the first name stream this body advances.
 * @source 0x80144DF2 @kind data
 */
extern u8 D_80144DF2;
/* Shared selection counter of the second name stream this body advances.
 * @source 0x80144DF5 @kind data
 */
extern u8 D_80144DF5;
/* Twelve-byte name buffer filled from the first stream before its cue queues.
 * @source 0x801490D8 @kind data
 */
extern u8 itemNameStrings[];
/* Terminator byte cleared after the first buffer above is filled.
 * @source 0x801490E4 @kind unknown
 */
extern u8 itemNameTerminator[];
/* Twelve-byte name buffer filled from the second stream before its cue queues.
 * @source 0x801490F8 @kind data
 */
extern u8 sharedTextStrings[];
/* Terminator byte cleared after the second buffer above is filled.
 * @source 0x80149104 @kind unknown
 */
extern u8 D_80149104[];

extern void strncpy(u8* dst, const u8* src, u32 count);
u8 addGroupedEntryQuantity(u8 arg0, u8 arg1, u8 arg2, u8 arg3); /* @source 0x801650B4 */
u8* getEquipRecordBase(s32 arg0, u8 arg1); /* @source 0x80165D48 */
void startFrontendAction(s32 action_id);
void playMainCue(u32 arg0); /* @source 0x80150284 */
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void queueFrontendCue(u32 cue_id);

/* @source 0x801FD0DC
 * @behavior Overlay primary-state handler: it steps the shared secondary
 * scene state byte D_80146875 through a 22-entry case table in which only
 * states 0, 1, 10, 12, 20 and 21 (0x15) have a body; every other value, and
 * every value above 0x15, falls to the epilogue. State 0 arms progress 0x1E and
 * secondary state 1 unless D_80143BB0 already reads 2. State 1, at progress
 * 0x1F, advances the selection counter D_80144DF2 and gates the next entry
 * through addGroupedEntryQuantity mode 1: a zero answer raises the progress byte to 0x20
 * and joins the reset tail, while a nonzero answer copies the twelve-byte name
 * getEquipRecordBase answers for mode 1 and that entry into itemNameStrings, clears its
 * terminator itemNameTerminator, queues front-end action 0x94 through startFrontendAction,
 * latches D_80143BB0 to 2, sets flag bit 0x22 of D_8014686C, queues cue 0x106
 * and arms secondary state 0x15. State 10 latches progress 0x23 and secondary
 * state 0x0C unless D_80143BB0 reads 2. State 12 mirrors state 1 over the
 * second selection counter D_80144DF5 at progress 0x24, with action 0x95, flag
 * bit 0x23 and the name buffer sharedTextStrings with terminator D_80149104. State 20
 * requests front-end mode 1 through playMainCue, latches D_80143BB0 to 2 and
 * arms secondary state 0x15. State 21, unless D_80143BB0 reads 2, clears the
 * progress byte and joins the reset tail, which clears scenarioWindowState, runs
 * releaseFrontendOverlay and clears D_80146875 and D_80146874. It takes no arguments and
 * returns nothing; its 0x20-byte frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSecondaryStateSequence(void) {
  switch (D_80146875) {
    case 0:
      if (D_80143BB0 == 2u) {
        break;
      }
      g_ScenarioProgress = 0x1Eu;
      D_80146875 = 1u;
      break;

    case 1: {
      u8* progress = &g_ScenarioProgress;
      u8* field;

      if (*progress != 0x1Fu) {
        break;
      }

      field = &D_80144DF2;
      if (addGroupedEntryQuantity(1, *field + 1, 1, 0) == 0) {
        *progress = 0x20u;
        scenarioWindowState = 0u;
        releaseFrontendOverlay();
        D_80146875 = 0u;
        D_80146874 = 0u;
      } else {
        strncpy(itemNameStrings, getEquipRecordBase(1, *field + 1), 12);
        itemNameTerminator[0] = 0u;
        startFrontendAction(0x94);
        D_80143BB0 = 2u;
        setSharedFlagBit(D_8014686C, 0x22);
        queueFrontendCue(0x106);
        D_80146875 = 0x15u;
      }
      break;
    }

    case 10:
      if (D_80143BB0 == 2u) {
        break;
      }
      g_ScenarioProgress = 0x23u;
      D_80146875 = 0xCu;
      break;

    case 12: {
      u8* progress = &g_ScenarioProgress;
      u8* field;

      if (*progress != 0x24u) {
        break;
      }

      field = &D_80144DF5;
      if (addGroupedEntryQuantity(2, *field + 1, 1, 0) == 0) {
        *progress = 0x25u;
        scenarioWindowState = 0u;
        releaseFrontendOverlay();
        D_80146875 = 0u;
        D_80146874 = 0u;
      } else {
        strncpy(sharedTextStrings, getEquipRecordBase(2, *field + 1), 12);
        D_80149104[0] = 0u;
        startFrontendAction(0x95);
        D_80143BB0 = 2u;
        setSharedFlagBit(D_8014686C, 0x23);
        queueFrontendCue(0x106);
        D_80146875 = 0x15u;
      }
      break;
    }

    case 20:
      playMainCue(1);
      D_80143BB0 = 2u;
      D_80146875 = 0x15u;
      break;

    case 21:
      if (D_80143BB0 == 2u) {
        break;
      }
      g_ScenarioProgress = 0u;
      scenarioWindowState = 0u;
      releaseFrontendOverlay();
      D_80146875 = 0u;
      D_80146874 = 0u;
      break;
  }
}
