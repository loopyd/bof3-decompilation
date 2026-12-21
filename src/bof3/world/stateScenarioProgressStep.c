#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */
extern u8 itemNameStrings[]; /* @source 0x801490D8 @kind data */
extern u8 itemNameTerminator; /* @source 0x801490E4 @kind data */

extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */
extern u8* getEquipRecordBase(s32 arg0, u8 arg1); /* @source 0x80165D48 */
extern u8 addGroupedEntryQuantity(u8 arg0, u8 arg1, u8 arg2, u8 arg3); /* @source 0x801650B4 */
extern void playMainCue(u32 arg0); /* @source 0x80150284 */
extern void setSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
extern void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* @source 0x801F2C7C
 * @behavior Three-stage handler on the shared state byte fairyProgress, which is
 *           read with `lb` at 0x801F2C90, so the cell is declared s8: stage 0
 *           stores 0x0A into the shared scenario progress byte
 *           g_ScenarioProgress, dispatches sound cue 0x10D through
 *           queueFrontendCue and stores 1 into the state byte; stage 1 runs only
 *           while g_ScenarioProgress reads 0x0B, resolves the name for entry 0
 *           of stream 0x59 through getEquipRecordBase, copies its twelve bytes into
 *           the shared name buffer itemNameStrings with a narrow byte-index loop,
 *           clears the terminator cell itemNameTerminator, and when the shared cue gate
 *           addGroupedEntryQuantity(0, 0x59, 1, 0) answers nonzero, dispatches sound cue
 *           0x106 through queueFrontendCue, starts action selector 2 through
 *           playMainCue and sets flag bit 0x68 of the shared flag bank
 *           exeFlagBank through setSharedFlagBit, otherwise starts action selector
 *           3 through playMainCue; both arms then store 2 into the shared
 *           front-end mode byte D_80143BB0 and into the state byte; stage 2
 *           only while D_80143BB0 differs from the state byte calls the shared
 *           release helper releaseFrontendOverlay and clears g_ScenarioProgress,
 *           uiMode and the state byte. Any other state value returns
 *           without touching memory. Takes no arguments, returns nothing and
 *           builds a 0x18-byte frame keeping $ra at 0x14 and $s0 at 0x10 (the
 *           state-byte address).
 *
 * Naming evidence: the body is a state handler over the shared state byte
 * 0x801448EC whose three stages gate on and advance the shared scenario
 * progress byte g_ScenarioProgress (0x0A, 0x0B and clear), resolve the stage
 * name and cue selector through the shared name helper getEquipRecordBase and cue
 * gate addGroupedEntryQuantity into the shared twelve-byte name buffer itemNameStrings, and
 * latch the shared front-end mode byte 0x80143BB0 to 2. Those cell and helper
 * roles are the ones the exact lifts stateProgressSequence,
 * stateGateStatusSelect, stateEquipmentNameSelector and claimMapCellRecord4
 * recorded when this seed was written; this span carries no jal and no
 * payload word equal to 0x801F2C7C, so its caller and parameter roles stay
 * structural (no arguments).
 *
 * Shape evidence: the prologue loads the full address of fairyProgress into $s0
 * (lui at 0x801F2C84, addiu at 0x801F2C88), the top read and the stage-0 and
 * stage-2 stores address the cell through that pointer ($s0), and the stage-1
 * store addresses 0x801448EC directly with lui $at, which is the same mix the
 * exact lift stepFrontendProgress recorded for the same 0x801F3254-family
 * prologue plus a direct symbol store. The loop counter is a narrow unsigned
 * byte because the original narrows the index with andi 0xFF for both the
 * helper answer read and the buffer write and tests it with sltiu 0xC. One
 * scan of every payload under out/binaries found no other 0x174-byte span
 * byte-identical to this body and no word-level opcode/register-field family
 * member, so the body was written directly from this span's own bytes.
 *
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScenarioProgressStep(void) {
  s8* progress;
  s8 state;
  u8 i;
  u8* name;

  progress = &fairyProgress;
  state = *progress;
  switch (state) {
  case 0:
    g_ScenarioProgress = 0xA;
    queueFrontendCue(0x10D);
    *progress = 1;
    break;
  case 1:
    if (g_ScenarioProgress == 0xB) {
      name = getEquipRecordBase(0, 0x59);
      for (i = 0; i < 12; i++) {
        itemNameStrings[i] = name[i];
      }
      itemNameTerminator = 0;
      if (addGroupedEntryQuantity(0, 0x59, 1, 0) != 0) {
        queueFrontendCue(0x106);
        playMainCue(2);
        setSharedFlagBit(&exeFlagBank, 0x68);
      } else {
        playMainCue(3);
      }
      D_80143BB0 = 2;
      fairyProgress = 2;
    }
    break;
  case 2:
    if (D_80143BB0 != state) {
      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      uiMode = 0;
      *progress = 0;
    }
    break;
  }
}
