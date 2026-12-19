#include "bof3/bof3.h"

/* Shared mode byte of the resident executable, outside this overlay image. The
 * body reads it with a signed byte load and uses it both as the status table
 * index and as the switch selector, so it is signed here as this target's
 * exact publish siblings declare it. */
extern s8 D_801490C7; /* @source 0x801490C7 @kind data */

/* Shared status halfword of the resident executable; this body publishes the
 * selected table entry into it and the mode-3 zero answer stores 9. */
extern u16 D_801490A8; /* @source 0x801490A8 @kind data */

/* Shared main-RAM flag bank of the resident executable; the arms drive bits
 * 0x93, 0x94 and 0x33 of it. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Overlay halfword status table kept in this payload's script/data blob at
 * 0x801F409C. The body scales the signed mode by two and reads one halfword
 * from this base, so an element is a halfword; modes 0 to 4 read 4, 5, 6, 8
 * and 0xFFFF, which are the five halfwords this base reaches. */
extern u16 D_801F4F5C[]; /* @source 0x801F4F5C @kind table */

/* Shared set-bit and clear-bit helpers of the resident executable: they take
 * the flag bank base by address and the bit index as their second argument. */
extern void setSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B580 */
extern void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */

/* Shared flag query of the resident executable; the mode-3 arm tests its
 * answer for selector 6 against zero. */
extern u32 querySharedSelector(u32 arg0); /* @source 0x80166140 */

/* @source 0x801F37AC
 * @behavior Overlay mode status and flag handler. It loads the shared mode
 *           byte 0x801490C7 with a signed byte read, scales it by two and
 *           indexes this overlay's halfword status table at 0x801F4F5C,
 *           publishing the selected halfword into the shared status halfword
 *           0x801490A8. It then switches on the same mode byte: the merged
 *           mode-0/default arm sets bit 0x93, clears bit 0x94 and sets bit 0x33
 *           of the shared flag bank 0x80144F28; mode 1 clears 0x93, sets 0x94
 *           and sets 0x33; mode 2 clears 0x93, clears 0x94 and sets 0x33; mode
 *           3 queries the shared selector helper 0x80166140 with 6 and, when
 *           the answer is nonzero, sets 0x93, 0x94 and 0x33, while the zero
 *           answer stores 9 into 0x801490A8 and clears 0x33; mode 4 returns
 *           without touching the bank. It takes no arguments and returns
 *           nothing; the 0x18-byte frame saves $ra at 0x14 and $s0 at 0x10, and
 *           $s0 holds the bank address across the helper calls.
 *
 * Name evidence: the body publishes the shared status halfword from the shared
 * mode byte through this overlay's halfword table and then drives the shared
 * flag bank bits for each mode, so the name states the status publish and the
 * mode-indexed flag work. The pointer word 0x801F37AC at 0x801F4F14 is the
 * ninth entry of the ascending code-pointer run that starts at 0x801F4EF4
 * inside the payload's script/data blob at 0x801F409C, and no in-image jal
 * reaches this span, so the blob carries its arguments and the handler takes
 * none.
 *
 * Shape evidence: the status publish and switch prologue follow the reviewed
 * dispatchSharedModeByteTable2C04 family siblings, and the flag bank arm idiom
 * follows the exact publishLatchFlagPair at 0x801F3730 in its own overlay.
 * The jump table is the compiler's: this target's
 * [[matching.section_placements]] row for the .rodata section at 0x801F2C04
 * places the five words the payload keeps in its leading table data there.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishModeStatusFlags(void) {
  s32 mode;

  mode = D_801490C7;
  D_801490A8 = D_801F4F5C[mode];
  switch (mode) {
  case 0:
  default:
    setSharedFlagBit(&exeFlagBank, 0x93);
    clearSharedFlagBit(&exeFlagBank, 0x94);
    setSharedFlagBit(&exeFlagBank, 0x33);
    break;
  case 1:
    clearSharedFlagBit(&exeFlagBank, 0x93);
    setSharedFlagBit(&exeFlagBank, 0x94);
    setSharedFlagBit(&exeFlagBank, 0x33);
    break;
  case 2:
    clearSharedFlagBit(&exeFlagBank, 0x93);
    clearSharedFlagBit(&exeFlagBank, 0x94);
    setSharedFlagBit(&exeFlagBank, 0x33);
    break;
  case 3:
    if (querySharedSelector(6) != 0) {
      setSharedFlagBit(&exeFlagBank, 0x93);
      setSharedFlagBit(&exeFlagBank, 0x94);
      setSharedFlagBit(&exeFlagBank, 0x33);
    } else {
      D_801490A8 = 9;
      clearSharedFlagBit(&exeFlagBank, 0x33);
    }
    break;
  case 4:
    break;
  }
}
