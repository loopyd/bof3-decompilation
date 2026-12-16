#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
/* Shared frame counter. @source 0x80143E6C @kind unknown */
extern s32 D_80143E6C;

void func_801F3C3C(s32 arg0);
void func_80196070(void);

/* @source 0x801F6FB0
 * @behavior Entry 1 of the three-word overlay handler run at 0x801FDD48
 * (incrementWorkSetCounter / this function / callWorkSubState3), reached
 * through the byte-1 dispatcher run based at 0x801FDD14. It reads the
 * scratchpad work-object pointer cell at 0x1F800044 before its frame setup and
 * hands that object's word at offset 0x10 to the resident helper at 0x801F3C3C.
 * It then reloads the same cell and advances the object's word at 0x10 by one
 * when the shared frame counter at 0x80143E6C reads zero in its low nibble,
 * storing the result unconditionally, and calls the shared work-area reset
 * helper at 0x80196070 when the stored value is zero. Takes no arguments,
 * returns nothing, and its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advancePeriodicCounter(void) {
  u8* work;
  s32 counter;

  func_801F3C3C(*(s32*)(workPointerCell + 0x10));
  work = workPointerCell;
  counter = *(s32*)(work + 0x10) + (((u32)D_80143E6C & 0xF) < 1);
  *(s32*)(work + 0x10) = counter;
  if (counter == 0) {
    func_80196070();
  }
}
