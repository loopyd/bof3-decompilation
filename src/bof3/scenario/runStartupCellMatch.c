#include "bof3/scenario/scena02_state.h"

/* Shared selector byte this overlay's front-end pattern code branches on; it is
 * read as the same absolute cell the resident front-end code uses.
 * @source 0x80144F5A @kind data
 */
extern u8 D_80144F5A;
/* Shared mode halfword, read both as the unsigned halfword the first pattern
 * test subtracts from and as the signed halfword the later pattern tests
 * compare, so it is declared as a byte array and each site casts the width it
 * needs. The identical signed halfword sits at 0x80145ECA.
 * @source 0x80145EC6 @kind data
 */
extern u8 sharedScrollXState[];
/* @source 0x80145ECA @kind data */
extern u8 sharedScrollYState[];
/* Third byte of the pattern this body matches; its role is not evidenced, so it
 * stays address-anchored like the world-overlay reader that keys a record on it.
 * @source 0x80145EDB @kind data
 */
extern u8 panelTemplateKeyState;
/* Leading byte of the shared game-mode record the pattern tests read.
 * @source 0x80145E98 @kind data
 */
extern u8 recordGameModeTable;
/* @source 0x801FC7E4
 * @behavior Front-end pattern trigger. It returns at once unless the shared
 *           selector byte D_80144F5A reads 0 or 3, and then runs the same
 *           action for each of three recorded four-cell patterns it matches:
 *           the unsigned halfword at 0x80145EC6 in 0x44..0x45 with the signed
 *           halfword at 0x80145ECA = 0x3F, panelTemplateKeyState = 0x42 and recordGameModeTable =
 *           1; the signed halfword at 0x80145EC6 = 0x46 with 0x80145ECA = 0x3E,
 *           panelTemplateKeyState = 0x45 and recordGameModeTable = 7; and 0x80145EC6 = 0x44 with
 *           0x80145ECA = 0x3E, panelTemplateKeyState = 0x43 and recordGameModeTable = 3. The
 *           action runs the shared front-end startup helper startFrontendSession
 *           (0x8015C088), sets the shared progress byte g_ScenarioProgress
 *           (0x80146864) to 0x23, clears the shared bytes 0x80146865,
 *           0x80146866 and 0x80146867, clears the shared sub-state byte
 *           D_80146875 and then requests primary scene state 0x1A through
 *           D_80146874. The three tests run in that order and each ends at the
 *           same store run, so the third pattern re-reads 0x80145EC6 after the
 *           first two have already rejected 0x44. Takes no arguments and
 *           returns nothing; the 0x18-byte frame only keeps $ra across the
 *           call, every shared-byte store materialises the 0x8014 page in $at
 *           on its own, and the constant 0x1A is materialised in $v0 straight
 *           after the call and survives the five clearing stores, so the store
 *           order 0x80146864, 0x80146865, 0x80146866, 0x80146867, D_80146875,
 *           D_80146874 is the source statement order. The three-test pattern
 *           walk is the one the exact same-target sibling
 *           queuePrimaryCellMatch
 *           showed, and the six-statement store run is the one the exact
 *           same-target sibling
 *           requestState19Clear
 *           showed; this body writes its own literals. No image word names
 *           0x801FC7E4, so the overlay reaches this body only through the
 *           front-end handler table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runStartupCellMatch(void) {
  if (D_80144F5A == 0 || D_80144F5A == 3) {
    if ((u16)(*(u16*)(sharedScrollXState + 0x0) - 0x44) < 2 &&
        *(s16*)(sharedScrollYState + 0x0) == 0x3F &&
        panelTemplateKeyState == 0x42 &&
        recordGameModeTable == 1) {
      SCENA02_START_AND_REQUEST(0x23, 0x1A);
    }
    if (*(s16*)(sharedScrollXState + 0x0) == 0x46 &&
        *(s16*)(sharedScrollYState + 0x0) == 0x3E &&
        panelTemplateKeyState == 0x45 &&
        recordGameModeTable == 7) {
      SCENA02_START_AND_REQUEST(0x23, 0x1A);
    }
    if (*(s16*)(sharedScrollXState + 0x0) == 0x44 &&
        *(s16*)(sharedScrollYState + 0x0) == 0x3E &&
        panelTemplateKeyState == 0x43 &&
        recordGameModeTable == 3) {
      SCENA02_START_AND_REQUEST(0x23, 0x1A);
    }
  }
}
