#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
extern u8* D_801FDFC0;

void renderEffectLayerGradient(u8* block);
void func_80196070(void);

/* @source 0x801F7C9C
 * @behavior Entry 1 of the twelve-word overlay handler run based at 0x801FDDC0
 * and word 9 of the ten-word run based at 0x801FDDC8. It hands the block
 * pointer published in the overlay cell at 0x801FDFC0 to the effect-table pass
 * at 0x801F9330, then reads the scratchpad work object's word at offset 0x0C
 * and, while that word is at least 9, re-reads the cell and subtracts 0x40 from
 * the block's halfword at offset 0x510 (the shared halfword at 0x800E5134). It
 * then re-reads the work pointer and decrements the word at 0x0C, storing it
 * unconditionally, and calls the shared work-area reset helper at 0x80196070
 * when the decremented word reaches zero. Takes no arguments, returns nothing,
 * and its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void lowerCountdownField(void) {
  u8* block;
  u8* work;

  renderEffectLayerGradient(D_801FDFC0);
  if (*(s32*)(workPointerCell + 0x0C) >= 9) {
    block = D_801FDFC0;
    *(u16*)(block + 0x510) -= 0x40;
  }
  work = workPointerCell;
  if (--*(s32*)(work + 0x0C) == 0) {
    func_80196070();
  }
}
