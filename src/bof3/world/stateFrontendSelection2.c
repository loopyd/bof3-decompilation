#include "bof3/bof3.h"

/* Shared front-end state-entry progress byte the dispatch switches on. The
 * original reads it with a signed `lb`, so it is declared signed here while
 * every store the body makes is a plain byte store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared front-end phase byte the sequence latches to 2 and then waits on to
 * leave 2. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared front-end flag byte the release state clears. */
extern u8 D_8014504A; /* @source 0x8014504A @kind data */

/* Shared front selector bundle the release state requests: the seed halfword
 * and the two context words the selector request consumes. */
extern u16 D_80145048; /* @source 0x80145048 @kind data */
extern u32 D_80145040; /* @source 0x80145040 @kind data */
extern u32 D_80145044; /* @source 0x80145044 @kind data */

/* Shared main-executable helpers outside this payload; the generated
 * undefined_funcs_auto.txt of this target binds their raw addresses, so no
 * target map row is added.
 * @source 0x8015C088 @kind function */
extern void startFrontendSession(void); /* @source 0x8015C088 */
/* @source 0x80150224 @kind function */
extern void startFrontendAction(s32 action_id); /* @source 0x80150224 */
/* @source 0x8015B5A8 @kind function */
extern void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
/* @source 0x8019FA28 @kind function */
extern void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                           u8 context_kind);

/* Target-local release-and-clear body at 0x801F2CA4 of this overlay. */
extern void clearUiSelectionState(void);

/* @source 0x801F2CDC
 * @behavior Three-state front-end sequence of this overlay keyed by the shared
 *           state-entry progress byte fairyProgress. State 0 starts the shared
 *           front end through startFrontendSession, requests action 2 through
 *           startFrontendAction, latches the shared phase byte D_80143BB0 to 2 and
 *           increments the progress byte. State 1 returns while that phase
 *           byte still reads 2 and otherwise clears the shared UI selection
 *           state through clearUiSelectionState. State 2 returns while the
 *           phase byte still reads 2 and otherwise clears the shared UI
 *           selection state, clears the shared flag byte D_8014504A, raises
 *           flag 0x77 of the main-RAM flag bank reached 0x63C bytes past the
 *           progress byte through clearSharedFlagBit and resolves the front
 *           selection context through func_8019FA28 from the shared bundle:
 *           seed halfword D_80145048 and context words D_80145040 and
 *           D_80145044 with kind 4. Every other progress value returns
 *           untouched. Takes no arguments and returns nothing; the 0x18-byte
 *           frame keeps ra and s0, with s0 holding the progress-byte address.
 *           The payload holds neither the address word 0x801F2CDC nor a jal
 *           encoding that reaches it, so its caller sits outside the payload
 *           and the parameter roles stay structural.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: 0x801448EC is the shared front-end state-entry progress
 * byte the reviewed exact lifts stateFrontendSequence, stepFrontendProgress,
 * releaseFrontendSetProgress and dispatchEntryStages of the same family
 * switch on with the signed lb this body uses; 0x80143BB0 is the shared
 * front-end phase byte they latch to 2 and wait to leave 2; 0x8014504A is the
 * shared flag byte cleared beside the release; and 0x80145048, 0x80145040 and
 * 0x80145044 are the shared front selector bundle seed halfword and context
 * words the exact lift requestFrontSelectionOnce publishes and
 * resolveFrontSelection consumes. The helper at 0x8019FA28 is the front
 * selector/context setter resolveFrontSelection, 0x8015C088 is the shared
 * front-end startup helper, 0x80150224 is the shared action request,
 * 0x8015B5A8 raises a flag of the main-RAM bank reached 0x63C bytes past the
 * progress byte, and clearUiSelectionState is the established target-local
 * name for the release-and-clear body at 0x801F2CA4 this sequence calls at its
 * own payload offsets 0x16C and 0x190. The leading state category and the
 * FrontendSelection tokens follow that shared progress-byte sequence and its
 * release/selection tail.
 *
 * Shape evidence: the switch dispatch, signed lb progress representation,
 * kept s0 base, phase-byte guards and statement order follow the reviewed
 * exact four-state sibling stateFrontendSelection at emi/world03/area131/13
 * 0x801F2F54, whose original bytes sit at offset 0x354 of that payload. This
 * span wrote its own literals and cell bindings from its own bytes: states 0,
 * 1 and 2; action 2; phase value 2; flag 0x77; the shared bundle cells
 * D_80145048, D_80145040 and D_80145044 with kind 4; and no mode-halfword
 * toggle. The sibling differs in state count and in tail constants, so the
 * relation is a near-shape family that supplies shape and naming evidence
 * only, not clone proof.
 *
 * Lever evidence: the 0x104-byte span opens with its own frame-creating
 * prologue and closes with jr ra inside its declared boundaries (payload
 * offsets 220 through 480), so the data and carve levers are ineligible. An
 * exact scan of all 398 extracted payloads under out/binaries found only this
 * span at its own offset 220; j/jal-immediate-masked and
 * all-immediate-masked scans also returned only that self hit, and the same
 * exact setup recovered the three known byte-identical copies of the
 * 0x38-byte clearUiSelectionState span (this payload 0xA4, emi/world03/area131/13
 * 0x31C and emi/etc/commu00/00 0x2A84), so the clone lever is ineligible.
 */
void stateFrontendSelection(void) {
  s8* state;

  state = &fairyProgress;
  switch (*state) {
  case 0:
    startFrontendSession();
    startFrontendAction(2);
    D_80143BB0 = 2;
    *state = *state + 1;
    break;
  case 1:
    if (D_80143BB0 != 2) {
      clearUiSelectionState();
    }
    break;
  case 2:
    if (D_80143BB0 != 2) {
      clearUiSelectionState();
      D_8014504A = 0;
      clearSharedFlagBit(state + 0x63C, 0x77);
      func_8019FA28(D_80145048, D_80145040, D_80145044, 4);
    }
    break;
  }
}
