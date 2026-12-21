#include "bof3/bof3.h"

/* Shared gate byte the overlay entry handlers branch on; read with lb, so
 * signed. */
extern s8 D_801490C7; /* @source 0x801490C7 @kind data */

/* Shared status halfword the entry handlers latch, stored with sh. */
extern u16 D_801490A8; /* @source 0x801490A8 @kind data */

/* Shared step counter byte advanced on the gate arm and read as the count on
 * the formatter arm; read with lbu and stored with sb. */
extern u8 D_80146867; /* @source 0x80146867 @kind data */

/* Shared scenario flag word the flag helper sets bit 0x12 in; read with lw. */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */

/* Shared UI text buffer the decimal count is formatted into. */
extern u8 sharedTextStrings[]; /* @source 0x801490F8 @kind data */

/* Payload-local "%d" format string at the head of the tabledata segment. */
extern u8 D_801F2C04[]; /* @source 0x801F2C04 @kind data */

/* Shared code mapper: table pair, byte code and search mode; answers with the
 * mapped byte or zero when the code is absent. */
extern s32 func_8016628C(s32 table, s32 code, s32 mode);

/* Shared EXE-side helper taking an amount and a flag word. */
extern void func_8016666C(s32 arg0, s32 arg1);

/* Shared setter taking the helper group, the selected code, 1 and 0. */
extern u8 setSlotGroupValue(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x801665A0 */

/* Shared scenario flag bit-set helper taking the flag word and bit number. */
extern void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */

extern int sprintf(char* buffer, const char* format, ...);

/* @source 0x801F2C98
 * @behavior Entry handler that publishes the shared status halfword
 *   0x801490A8 from the signed shared gate byte 0x801490C7. While the gate
 *   byte is nonzero it increments the shared byte 0x80146867, publishes 0x31
 *   unless the masked count reaches 8, in which case it clears that byte and
 *   publishes 0x34. When the gate byte is zero it asks the shared code mapper
 *   func_8016628C for code 3 (table 0, mode 0) and publishes 0x32 when that
 *   code is absent. When the code is present it derives an amount of ten plus
 *   ten times the shared byte 0x80146867 (ten when the byte reads zero),
 *   formats the amount with sprintf into the shared text buffer 0x801490F8
 *   through the payload-local "%d" string 0x801F2C04, publishes 0x30, then
 *   runs func_8016666C(amount, 0), setSlotGroupValue(0, 3, 1, 0) and
 *   setSharedFlagBit(D_8014686C, 0x12) before returning. Takes no arguments and
 *   returns nothing; its 0x18-byte frame keeps $ra at 0x14 and the formatter
 *   amount in $s0 at 0x10, and every arm joins on the final bare `jr $ra`.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the name records the body's single published output, the
 * shared status halfword 0x801490A8, whose selected value is driven by the
 * step counter 0x80146867 and the formatted count, matching the sibling
 * selectThresholdStatus and publishModeStatusTable33 names of this target.
 *
 * Lever evidence: analysis data-candidates reports no data candidate for this
 * target, and the span opens with its own `addiu $sp,$sp,-0x18` prologue and
 * ends with its own `jr $ra` at 0x801F2D94, so no data or carve lever applies.
 * Clone is declined on payload evidence: a scan of all payloads under
 * out/binaries for these 260 bytes returned only this span at payload offset
 * 0x98, so no byte-identical sibling exists to prove.
 */
void publishCountStatus(void) {
  u8* state;
  s32 value;
  s32 amount;

  if (D_801490C7 == 0) {
    if (func_8016628C(0, 3, 0) != 0) {
      if (D_80146867 != 0) {
        amount = D_80146867 * 10 + 0xA;
      } else {
        amount = 0xA;
      }
      sprintf((char*)sharedTextStrings, (const char*)D_801F2C04, amount);
      D_801490A8 = 0x30;
      func_8016666C(amount, 0);
      setSlotGroupValue(0, 3, 1, 0);
      setSharedFlagBit(D_8014686C, 0x12);
      return;
    }
    value = 0x32;
  } else {
    state = &D_80146867;
    *state = *state + 1;
    if (*state != 8) {
      value = 0x31;
    } else {
      value = 0x34;
      *state = 0;
    }
  }
  D_801490A8 = value;
}
