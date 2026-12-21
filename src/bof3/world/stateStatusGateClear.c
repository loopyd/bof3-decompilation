#include "bof3/bof3.h"

extern s8 D_801490C7;
extern u16 D_801490A8;
extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairyProgress; /* @source 0x801448EC */

void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F4950
 * @behavior Stores 0xFFFF into the shared status halfword at 0x801490A8 on
 *           every path and, while the shared gate byte at 0x801490C7 is zero,
 *           runs the shared front-end startup helper startFrontendSession and then
 *           requests state entry 0x25 through the shared state byte at
 *           0x801448EB with progress 5 in the shared byte at 0x801448EC. The
 *           gate is read with `lb` (so the cell is s8) and that load is hoisted
 *           above the status store; `bnez` jumps to the epilogue, so the
 *           gate-clear path falls through its two byte stores into the frame
 *           restore. The 0x18-byte frame only keeps $ra across the helper call,
 *           and that call delay slot stays a nop because the helper takes no
 *           arguments. Each store materialises the 0x8014 page in $at on its
 *           own, and the two constants each need their own `addiu` because
 *           neither store writes zero. Takes no arguments and returns nothing.
 *
 * Name evidence: 0x801448EB is the state-entry byte and 0x801448EC the progress
 * byte of the shared tuple the setStatusFFFFAndStateEntry* handlers write,
 * 0x801490C7 is the shared gate byte those handlers branch on, and 0x8015C088
 * is the shared front-end startup helper the whole world family runs. The
 * payload names this body only from a table word: 0x801F645C holds 0x801F4950
 * as the first of the six handler pointers 0x801F4950, 0x801F49A4, 0x801F49F8,
 * 0x801F4A4C, 0x801F4A7C and 0x801F4A9C, and 0x801F64A8 points at that table
 * head, so no in-image `jal` reaches it and its roles stay structural.
 *
 * Shape: statement order, operand forms, offset spelling and declaration style
 * are taken from the near-identical sibling
 * setStatusFFFFAndRequestPrimaryState5Substate0WhenGateClearWorld02Area11113_801F33F8,
 * whose 0x50-byte body differs from this 0x54-byte span only in the two stored
 * constants (5 and 0 there against 0x25 and 5 here), the page and label
 * immediates of those two stores, and the branch offset that follows from the
 * extra `addiu v0,0,5` a non-zero second constant needs, so that sibling is
 * shape evidence rather than a clone. No byte-identical twin exists: the
 * 0x54-byte span was compared against all 396 payloads under out/binaries and
 * matched only itself.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStatusGateClear(void) {
  D_801490A8 = 0xFFFFu;
  if (D_801490C7 == 0) {
    startFrontendSession();
    uiMode = 0x25;
    fairyProgress = 5;
  }
}
