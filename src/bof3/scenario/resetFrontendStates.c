#include "bof3/bof3.h"

extern u8 D_80143BB0;
extern u8 D_80146874;
extern u8 D_80146875;

void releaseFrontendOverlay(void);

/* @source 0x801FD35C
 * @behavior Overlay reset handler: while the shared sub-state byte D_80146875
 * reads zero and the shared phase byte D_80143BB0 does not read 2, it calls the
 * shared release helper releaseFrontendOverlay and clears D_80146874 and D_80146875 to
 * zero. It takes no arguments, returns nothing, and its 0x18-byte frame keeps
 * $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetFrontendStates(void) {
  u8* state;

  state = &D_80146875;
  if (*state == 0) {
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      D_80146874 = 0;
      *state = 0;
    }
  }
}
