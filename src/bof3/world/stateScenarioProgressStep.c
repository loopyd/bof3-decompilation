#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 D_801448EB; /* @source 0x801448EB @kind data */
extern s8 D_801448EC; /* @source 0x801448EC @kind data */
extern u8 D_80144F28; /* @source 0x80144F28 @kind data */
extern u8 D_801490D8[]; /* @source 0x801490D8 @kind data */
extern u8 D_801490E4; /* @source 0x801490E4 @kind data */

extern void func_8015DF18(u16 cue);
extern u8* func_80165D48(s32 arg0, u8 arg1);
extern u8 func_801650B4(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
extern void func_80150284(u32 arg0);
extern void func_8015B580(void* flag_bank, u8 bit_index);
extern void func_8015C058(void);

/* @source 0x801F2C7C
 * @behavior Three-stage handler on the shared state byte D_801448EC, which is
 *           read with `lb` at 0x801F2C90, so the cell is declared s8: stage 0
 *           stores 0x0A into the shared scenario progress byte
 *           g_ScenarioProgress, dispatches sound cue 0x10D through
 *           func_8015DF18 and stores 1 into the state byte; stage 1 runs only
 *           while g_ScenarioProgress reads 0x0B, resolves the name for entry 0
 *           of stream 0x59 through func_80165D48, copies its twelve bytes into
 *           the shared name buffer D_801490D8 with a narrow byte-index loop,
 *           clears the terminator cell D_801490E4, and when the shared cue gate
 *           func_801650B4(0, 0x59, 1, 0) answers nonzero, dispatches sound cue
 *           0x106 through func_8015DF18, starts action selector 2 through
 *           func_80150284 and sets flag bit 0x68 of the shared flag bank
 *           D_80144F28 through func_8015B580, otherwise starts action selector
 *           3 through func_80150284; both arms then store 2 into the shared
 *           front-end mode byte D_80143BB0 and into the state byte; stage 2
 *           only while D_80143BB0 differs from the state byte calls the shared
 *           release helper func_8015C058 and clears g_ScenarioProgress,
 *           D_801448EB and the state byte. Any other state value returns
 *           without touching memory. Takes no arguments, returns nothing and
 *           builds a 0x18-byte frame keeping $ra at 0x14 and $s0 at 0x10 (the
 *           state-byte address).
 *
 * Naming evidence: the body is a state handler over the shared state byte
 * 0x801448EC whose three stages gate on and advance the shared scenario
 * progress byte g_ScenarioProgress (0x0A, 0x0B and clear), resolve the stage
 * name and cue selector through the shared name helper func_80165D48 and cue
 * gate func_801650B4 into the shared twelve-byte name buffer D_801490D8, and
 * latch the shared front-end mode byte 0x80143BB0 to 2. Those cell and helper
 * roles are the ones the exact lifts stateProgressSequence,
 * stateGateStatusSelect, stateEquipmentNameSelector and claimMapCellRecord4
 * recorded when this seed was written; this span carries no jal and no
 * payload word equal to 0x801F2C7C, so its caller and parameter roles stay
 * structural (no arguments).
 *
 * Shape evidence: the prologue loads the full address of D_801448EC into $s0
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

  progress = &D_801448EC;
  state = *progress;
  switch (state) {
  case 0:
    g_ScenarioProgress = 0xA;
    func_8015DF18(0x10D);
    *progress = 1;
    break;
  case 1:
    if (g_ScenarioProgress == 0xB) {
      name = func_80165D48(0, 0x59);
      for (i = 0; i < 12; i++) {
        D_801490D8[i] = name[i];
      }
      D_801490E4 = 0;
      if (func_801650B4(0, 0x59, 1, 0) != 0) {
        func_8015DF18(0x106);
        func_80150284(2);
        func_8015B580(&D_80144F28, 0x68);
      } else {
        func_80150284(3);
      }
      D_80143BB0 = 2;
      D_801448EC = 2;
    }
    break;
  case 2:
    if (D_80143BB0 != state) {
      func_8015C058();
      g_ScenarioProgress = 0;
      D_801448EB = 0;
      *progress = 0;
    }
    break;
  }
}
