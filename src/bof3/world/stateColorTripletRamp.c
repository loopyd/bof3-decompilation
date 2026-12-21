#include "bof3/bof3.h"

/* Scratchpad pointer cell of the work record this step advances. The original
 * folds the cell address into each access group (`lui`/`lw`) and re-reads the
 * cell before every store group, so each group re-reads the symbol instead of
 * reusing one loaded pointer.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Shared main-RAM front-end phase byte that this handler latches to 2 when it
 * queues the area action. */
extern u8 D_80143BB0;

/* Shared main-program front-end action helper at 0x80150224. */
void startFrontendAction(s32 action_id); /* @source 0x80150224 */

void renderFullscreenColorTile(void);

/* @source 0x801F2D00
 * @behavior Entry 1 of the four-word work-byte-1 handler table at 0x801F3C54,
 * the entry the neighbouring stateStepDispatch1 dispatcher selects with byte
 * 0x01 of the scratch work record published at the scratchpad pointer cell
 * 0x1F800044. It reads the record through the cell and decrements the countdown
 * byte at 0x09 in place (`lbu`/`addiu -1`/`sb`/`andi 0xFF`), then branches on
 * that updated value. While the countdown stays nonzero it increments the
 * record's three colour-channel bytes at 0x5D, 0x5E and 0x5F by one each,
 * re-reading the cell before every channel because a store through the loaded
 * pointer may alias the cell; this is the ramp that the preceding entry
 * 0x801F2CC4 seeds with a 0x3C frame countdown. When the countdown reaches zero
 * it queues area action 0x86 through the shared front-end helper startFrontendAction,
 * re-reads the cell, latches the shared phase byte D_80143BB0 to 2, and moves
 * the record's dispatch byte at 0x01 to 2 so the next frame reaches entry 2,
 * 0x801F2DBC. Every path then calls renderFullscreenColorTile to redraw the
 * full-screen tile from those colour bytes. The 0x18-byte frame keeps only $ra
 * at 0x10 across that call, and the original hoists the first fixed-address
 * cell load above the frame setup. No word in this payload encodes a jal to
 * this entry, so the handler table is its only reference; it takes no arguments
 * and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateColorTripletRamp(void) {
  u8* work;

  work = D_1F800044;
  if (--work[9] != 0) {
    work = D_1F800044;
    work[0x5D] += 1;
    work = D_1F800044;
    work[0x5E] += 1;
    work = D_1F800044;
    work[0x5F] += 1;
  } else {
    startFrontendAction(0x86);
    work = D_1F800044;
    D_80143BB0 = 2;
    work[1] = 2;
  }
  renderFullscreenColorTile();
}
