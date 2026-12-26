#include "bof3/bof3.h"

extern u8 D_80146875;

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F37BC
 * @behavior Overlay step: clears the shared scenario progress byte
 * g_ScenarioProgress 0x80146864, writes 0xF (15) into the shared secondary
 * sub-state byte D_80146875 and then runs the shared stateClearWorkHead
 * work-flag reset. Takes no arguments and returns nothing; the 0x18-byte
 * frame only keeps $ra across that call and the constant reaches the store
 * through $v0 while the zero store uses $zero directly.
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetProgressClearWork(void) {
  g_ScenarioProgress = 0;
  D_80146875 = 0xF;
  stateClearWorkHead();
}