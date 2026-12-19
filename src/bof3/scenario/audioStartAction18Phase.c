#include "bof3/bof3.h"

/* Shared front-end phase byte of the main executable: sub-state 0 latches this
 * byte to 2 and sub-state 1 holds until it stops reading 2.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared primary scenario state byte of the main executable: the release arm
 * requests primary state 0.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared front-end action helper of the main executable, outside this payload:
 * it starts the action its argument ids.
 * @source 0x80150224 @kind function
 */
extern void startFrontendAction(s32 arg0);

/* Shared front-end release helper of the main executable, outside this payload.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* @source 0x801FCCFC
 * @behavior Two-step handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875): it takes that byte's address once into a local
 * pointer, reads it with `lbu` once as the switch selector and runs one of two
 * sequences over it. Sub-state 0 starts front-end action 0x18 through the
 * shared action helper startFrontendAction (0x80150224), latches the shared
 * front-end phase byte D_80143BB0 (0x80143BB0) to 2 and advances the sub-state
 * byte to 1. Sub-state 1 returns while that phase byte still reads 2 and, once
 * it differs, runs the shared front-end release helper releaseFrontendOverlay
 * (0x8015C058), clears the shared main-RAM bytes scenarioWindowState (0x80146865) and
 * D_80146866 (0x80146866), clears the sub-state byte and requests primary
 * scenario state 0 by storing 0 in the shared primary state byte D_80146874
 * (0x80146874). Any other sub-state value returns without touching any byte.
 * It takes no arguments and returns nothing, and its 0x18-byte frame keeps $ra
 * and $s0, the latter because the pointer to the sub-state byte stays live
 * across both calls; the `lui`/`addiu` pair that forms that pointer is
 * scheduled between the two prologue saves.
 *
 * No byte-identical copy of these 0xA0 bytes exists in any of the 396 EMI
 * payloads under `out/binaries/emi`, so the clone lever is declined on
 * measurement. The body was seeded from the in-target exact sibling
 * audioLatchPhaseRelease (0x801FCD9C), which carries the same statement order,
 * the same saved sub-state pointer and the same delay-slot constants 1 and 2,
 * and is adjusted here from this span's own bytes: action 0x18 in place of
 * 0x34, two extra stores clearing scenarioWindowState and D_80146866 in the release
 * arm, and the primary state store of 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioStartAction18Phase(void) {
  u8 *substate = &D_80146875;

  switch (*substate) {
  case 0:
    startFrontendAction(0x18);
    D_80143BB0 = 2;
    *substate = 1;
    break;
  case 1:
    if (D_80143BB0 != 2) {
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      *substate = 0;
      D_80146874 = 0;
    }
    break;
  }
}
