#include "bof3/bof3.h"

/* Shared front-end mode halfword of the main executable: the start arm raises
 * mode bit 0x80.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable: the waiting arm runs
 * its release only once this byte reads 2.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146865 @kind data
 */
extern u8 scenarioWindowState;

/* Shared main-RAM byte of the main executable: the release arm clears it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared primary scenario state byte of the main executable: the release arm
 * requests primary state 9.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable and the switch
 * selector of this body.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared front-end record release helper of the main executable, outside this
 * payload: it takes the two cell arguments its callers supply.
 * @source 0x8015D404 @kind function
 */
extern void func_8015D404(u32 arg0, s32 arg1);

/* Shared front-end cue queue helper of the main executable, outside this
 * payload: it takes a selection id, cue level and cue shape.
 * @source 0x80161C20 @kind function
 */
extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);

/* Shared window opener of the main executable, outside this payload: it opens
 * the window named by its selector.
 * @source 0x801BE1B0 @kind function
 */
extern void func_801BE1B0(u32 arg0);

/* Shared front-end release helper of the main executable, outside this payload.
 * @source 0x8015C058 @kind function
 */
extern void releaseFrontendOverlay(void);

/* @source 0x801FCC24
 * @behavior Two-step handler over the shared scenario sub-state byte
 * D_80146875 (0x80146875): it takes that byte's address once into a local
 * pointer, reads it with `lbu` once as the switch selector and runs one of two
 * sequences over it. Sub-state 0 releases the front-end records through
 * func_8015D404 (0x8015D404) with (0, 0), queues the front-end cue
 * activateFrontendSelection (0x80161C20) with selection id 0x1A, level 0x64 and shape 8,
 * raises mode bit 0x80 of the shared halfword D_80146258 (0x80146258), opens
 * window 0xB through func_801BE1B0 (0x801BE1B0) and advances the sub-state
 * byte to 1. Sub-state 1 waits until the shared scenario progress byte
 * g_ScenarioProgress (0x80146864) reads 2, then runs the shared front-end
 * release helper releaseFrontendOverlay (0x8015C058), clears the shared main-RAM bytes
 * scenarioWindowState (0x80146865) and D_80146866 (0x80146866), stores sub-state
 * 0x2D in D_80146875 and requests primary scenario state 9 by storing 9 in the
 * shared primary state byte D_80146874 (0x80146874). Any other sub-state value
 * returns without touching any byte. It takes no arguments and returns
 * nothing, and its 0x18-byte frame keeps $ra and $s0, the latter because the
 * pointer to the sub-state byte stays live across the calls; the `lui`/`addiu`
 * pair that forms that pointer is scheduled between the two prologue saves.
 *
 * The payload refers to 0x801FCC24 through exactly one word, the pointer at
 * 0x801FE2F0: no `jal` or `j` immediate targets it, and that word is entry 21
 * of the contiguous code-pointer run based at 0x801FE29C that the exact
 * dispatcher callProgressTableHandler (0x801F7FC4) indexes with the shared
 * scenario progress byte D_80146872. No byte-identical copy of these 0xD0
 * bytes exists in any of the 396 EMI payloads under `out/binaries/emi`, so the
 * clone lever is declined on measurement. The body was written directly from
 * its original bytes, with the two-case switch and saved sub-state pointer
 * spelling of the in-target exact sibling audioStartAction18Phase (0x801FCCFC);
 * the single-byte stores of the release arm and their statement order come
 * from this span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueCue1ARequestPrimaryState(void) {
  u8 *substate = &D_80146875;

  switch (*substate) {
  case 0:
    func_8015D404(0, 0);
    activateFrontendSelection(0x1A, 0x64, 8);
    D_80146258 |= 0x80;
    func_801BE1B0(0xB);
    *substate = 1;
    break;
  case 1:
    if (g_ScenarioProgress == 2) {
      releaseFrontendOverlay();
      scenarioWindowState = 0;
      D_80146866 = 0;
      *substate = 0x2D;
      D_80146874 = 9;
    }
    break;
  }
}
