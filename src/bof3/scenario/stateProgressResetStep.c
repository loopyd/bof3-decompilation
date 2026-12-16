#include "bof3/bof3.h"

/* Shared main-RAM scenario progress byte at 0x80146864. It is a plain byte
 * load here and this target's generated undefined_syms_auto row already binds
 * the address, so the source keeps the plain map name. */
extern u8 g_ScenarioProgress;

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);
void renderFullscreenColorTile2(void);
void stateIndexedBaseService(
    void);

/* @source 0x801F7444
 * @behavior Work-object step handler of this overlay, reached while the
 * dispatch byte 0x01 of the work object published at scratchpad cell 0x1F800044
 * reads 4. It is word 4 of the sub-run D_801FBEFC (0x801FBF0C) that the frame
 * dispatcher func_801F7198 indexes with that byte, and word 7 of the
 * twelve-word handler run tintStepHandlers. It takes no arguments and returns
 * nothing. It reads the shared scenario progress byte g_ScenarioProgress
 * (0x80146864) with `lbu` (`lui $v1,0x8014` / `lbu $v1,0x6864($v1)`) and
 * compares it against 0x35 (`addiu $v0,$zero,0x35` / `bne $v1,$v0`): only when
 * that byte equals 0x35 does it call the shared work-area reset stateClearWorkHead,
 * whose exact scena0300 lift at 0x801F7334 records it clearing the work-object
 * header bytes 0x00-0x04. Both paths then call the overlay helpers renderFullscreenColorTile2
 * and stateIndexedBaseService
 * in that order with no arguments and with any result discarded, so the pair
 * runs on every call; that second helper publishes the work record selected by
 * the object's byte 6 and then the base record 0x80145E90, storing 2 into each
 * one's byte 0x29 around two calls of the shared service 0x8014D290. Every jal delay slot stays a nop,
 * and the 0x18-byte frame keeps only $ra at 0x10, stored in the delay slot of
 * that compare. It reads and writes no other state. No word in this payload
 * encodes a jal to 0x801F7444, so the two handler runs are its only references.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgressResetStep(void) {
  if (g_ScenarioProgress == 0x35) {
    stateClearWorkHead();
  }
  renderFullscreenColorTile2();
  stateIndexedBaseService();
}
