#include "bof3/bof3.h"

/* @source 0x80145024 @kind unknown */
extern u8 D_80145024;

void runSceneHandler(u8 index);
void dispatchSceneHandler(u8 index);

/* @source 0x801FCD38
 * @behavior Overlay phase handler reached by the jal of statePendingIdSetup
 *           in worlds 0x35 and 0x5E; it takes no arguments and returns
 *           nothing. It switches on the low seven bits of the shared phase
 *           byte D_80145024 through a seven-word case table: phase 0 runs
 *           runSceneHandler with handler 3 and dispatchSceneHandler with
 *           handler 1; phase 2 runs runSceneHandler with 4 and
 *           dispatchSceneHandler with 1; phase 3 runs runSceneHandler with 3
 *           and dispatchSceneHandler with 2; phase 4 runs runSceneHandler
 *           with 5 and dispatchSceneHandler with 3; phase 6 runs
 *           runSceneHandler with 4 and dispatchSceneHandler with 2; phases 1
 *           and 5 and every value at or above 7 fall to the epilogue. The
 *           0x18-byte frame keeps $ra alone, and the seven-word case table
 *           sits in the overlay table data at 0x801F727C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSceneHandlerPair(void) {
  switch (D_80145024 & 0x7F) {
    case 0:
      runSceneHandler(3);
      dispatchSceneHandler(1);
      break;

    case 2:
      runSceneHandler(4);
      dispatchSceneHandler(1);
      break;

    case 3:
      runSceneHandler(3);
      dispatchSceneHandler(2);
      break;

    case 4:
      runSceneHandler(5);
      dispatchSceneHandler(3);
      break;

    case 6:
      runSceneHandler(4);
      dispatchSceneHandler(2);
      break;
  }
}
