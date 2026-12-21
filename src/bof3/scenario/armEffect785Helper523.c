#include "bof3/bof3.h"

void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 */
void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */
void func_801C1630(void);

/* @source 0x801FCF44
 * @behavior Overlay per-record callback and entry 9 (the word at 0x801FD260) of
 * the code-pointer run at 0x801FD23C that the selector func_801FCC54
 * (0x801FCC54) indexes with the signed byte findPendingWorldRecord returns for the
 * four-byte overlay record at 0x801FD228; that run word is the only in-image
 * reference to this address and no in-image jal targets it. It first re-arms
 * the three-entry overlay effect group for ids 7, 8 and 5 through
 * armEffectGroup(7, 8, 5, 0), then calls the helper at 0x801C1400 with the
 * constant argument 0, then the per-id teardown helper tearEffectById with the
 * constant argument 5, and finally func_801C1630. It takes no arguments of its
 * own, reads no memory and writes none; the 0x18-byte frame only keeps $ra
 * across the four calls. The 68 bytes compare equal to the exact sibling
 * armEffect785Helper5 at 0x801FCE70
 * of this payload, and to the scena11/00 spans 0x801FAC04 and 0x801FACD8,
 * compared directly in the shipped payloads at their own load addresses. The
 * name records that proven behavior and the address anchor keeps it
 * target-qualified.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEffect785Helper52(void) {
  armEffectGroup(7, 8, 5, 0);
  func_801C1400(0);
  tearEffectById(5);
  func_801C1630();
}
