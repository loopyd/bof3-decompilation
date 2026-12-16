#include "bof3/bof3.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* Overlay draw routine at 0x801F3030, still unlifted assembly inside this
 * target, so only its prototype is declared. It takes one mode argument whose
 * low byte it reads back off its own frame. */
void func_801F3030(s32 mode);

/* @source 0x801F2FC4
 * @behavior Decrements byte +9 of the shared scratch work record published
 *           through the scratchpad pointer cell 0x1F800044 by four. When that
 *           byte reaches zero it calls the shared work-area reset helper at
 *           0x80196070; it then always hands the byte to the overlay draw
 *           routine at 0x801F3030. Each access re-reads the pointer cell.
 *           Uses a 0x18-byte frame keeping the return address at +0x10, takes
 *           no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decreaseWorkCounter(void) {
  PSX_REF(u8* volatile, SPAD_ADDRESS(0x44))[9] -= 4;
  if (PSX_REF(u8* volatile, SPAD_ADDRESS(0x44))[9] == 0) {
    stateClearWorkHead();
  }
  func_801F3030(PSX_REF(u8* volatile, SPAD_ADDRESS(0x44))[9]);
}