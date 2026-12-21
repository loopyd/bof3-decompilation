#include "bof3/bof3.h"

/* Shared gate byte this overlay's entry handlers branch on. It is read with lb,
 * so it is declared signed here. */
extern s8 areaMode; /* @source 0x801490C7 @kind unknown */

/* Shared status halfword the entry handlers latch, stored with sh. */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */

/* Shared mode index byte written with sb on the gated and unavailable paths. */
extern u8 D_801D4285; /* @source 0x801D4285 @kind unknown */

/* Shared code mapper of the main executable: its first argument selects a
 * table pair, its second is the byte code to search for and its third selects
 * the search mode, and it answers with the mapped byte or zero when the code is
 * absent. */
extern s32 func_8016628C(s32 table, s32 code, s32 mode);

/* Main-exe setter: the helper group, the new value, 1 and 0. Its result is
 * discarded here. */
extern u8 setSlotGroupValue(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x801665A0 */

/* @source 0x801F3BCC
 * @behavior Overlay status selector driven by the shared gate byte areaMode and
 *           four mapper codes. It loads areaMode with a signed byte read. While
 *           that gate byte is nonzero it selects status 0x64. When the gate byte
 *           is zero it asks the shared code mapper func_8016628C, in mode 0 for
 *           table 0, whether the codes 0x49, 0x3F, 0x27 and 0x1D are all
 *           present, comparing each masked 0xFFFF answer with zero; the first
 *           absent code selects status 0x63. When all four codes answer
 *           nonzero it calls the main-exe setter setSlotGroupValue for each code in
 *           that same order with group 0, the code, 1 and 0, stores 0x62 into
 *           the shared status halfword areaStatusCode and returns ahead of the
 *           mode byte store. Both the gated path and the absent-code path store
 *           their selected status (0x64 or 0x63) into areaStatusCode and then
 *           store 6 into the shared mode index byte at 0x801D4285. Takes no
 *           arguments and returns nothing; its 0x18-byte frame keeps the return
 *           address at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the gate byte 0x801490C7 and the status halfword 0x801490A8
 * are the same shared gate and status cells the exact siblings stateStatusModeGate
 * and stateWaitClaimFlag use, which pair a nonzero gate with 0x64 and the
 * shared mode byte 6; this span adds the four-code mapper gate through
 * func_8016628C and the matching setSlotGroupValue setter calls, with status 0x63
 * for an absent code and 0x62 for the complete four-code set. The range opens
 * on its own prologue, ends on its own jr ra at 0x801F3CCC, and the next
 * declared function starts at 0x801F3CD4.
 */
void stateGateCodeStatus(void) {
  s32 status;

  if (areaMode == 0) {
    if ((u16)func_8016628C(0, 0x49, 0) != 0 &&
        (u16)func_8016628C(0, 0x3F, 0) != 0 &&
        (u16)func_8016628C(0, 0x27, 0) != 0 &&
        (u16)func_8016628C(0, 0x1D, 0) != 0) {
      setSlotGroupValue(0, 0x49, 1, 0);
      setSlotGroupValue(0, 0x3F, 1, 0);
      setSlotGroupValue(0, 0x27, 1, 0);
      setSlotGroupValue(0, 0x1D, 1, 0);
      areaStatusCode = 0x62;
      return;
    }
    status = 0x63;
  } else {
    status = 0x64;
  }
  areaStatusCode = status;
  D_801D4285 = 6;
}
