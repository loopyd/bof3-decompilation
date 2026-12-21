#include "bof3/bof3.h"

/* Shared front-end state-entry progress byte the dispatch switches on. The
 * original reads it with a signed `lb`, so it is declared signed here while
 * every store the body makes is a plain byte store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared front-end phase byte the sequence latches to 2 and then waits on to
 * leave 2. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared front-end mode halfword whose bits 0x16 the final state toggles. */
extern u16 D_80146258; /* @source 0x80146258 @kind data */

/* Shared front-end flag byte the final state clears. */
extern u8 D_8014504A; /* @source 0x8014504A @kind data */

/* Shared main-executable helpers outside this payload; the generated
 * undefined_funcs_auto.txt of this target binds their raw addresses, so no
 * target map row is added. */
void startFrontendSession(void); /* @source 0x8015C088 */
void startFrontendAction(s32 action_id); /* @source 0x80150224 */
void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* Target-local release-and-clear body at 0x801F2F1C of this overlay. */
void clearUiSelectionState(void);

/* @source 0x801F2F54
 * @behavior Four-state front-end sequence of this overlay keyed by the shared
 *           state-entry progress byte at 0x801448EC. State 0 starts the shared
 *           front end through startFrontendSession, requests action 2 through
 *           startFrontendAction, latches the shared phase byte at 0x80143BB0 to 2
 *           and increments the progress byte. State 1 returns while that phase
 *           byte still reads 2 and otherwise clears the shared UI selection
 *           state through clearUiSelectionState. State 2 returns while the
 *           phase byte still reads 2 and otherwise advances the progress byte
 *           to 3. State 3 toggles bits 0x16 of the shared mode halfword at
 *           0x80146258, clears the UI selection state, clears the shared flag
 *           byte at 0x8014504A, sets flag 0x77 of the main-executable flag
 *           bank reached 0x63C bytes past the progress byte through
 *           clearSharedFlagBit and resolves the front selection context (0x79,
 *           0x1A0000, 0x350000, 3) through func_8019FA28. Every other value
 *           returns untouched. Takes no arguments and returns nothing; the
 *           0x18-byte frame keeps ra and s0, with s0 holding the progress-byte
 *           address.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: 0x801448EC was named the shared front-end state-entry
 * progress byte by the reviewed exact lifts stateFrontendSequence,
 * stepFrontendProgress and releaseFrontendSetProgress of the same family,
 * which switch on it with the signed `lb` this body uses; 0x80143BB0 is the
 * shared front-end phase byte they latch to 2 and wait to leave 2, and
 * 0x80146258 is the shared front-end mode halfword. The helper at 0x8019FA28
 * is the front selector/context setter the wider tree lifts as
 * resolveFrontSelection, and clearUiSelectionState was the established
 * target-local name for the release-and-clear body at 0x801F2F1C this sequence
 * calls twice. The leading `state` category follows the four-state switch on
 * that shared progress byte and the `Selection` token follows that release and
 * selection request.
 *
 * Shape seed: the switch dispatch, signed `lb` representation, kept s0 base,
 * phase-byte guards and statement order follow the reviewed exact lift
 * stateFrontendSequence at 0x801F38DC of emi/world00/area037/13 and the exact
 * lift stepReleaseOverlayChange at 0x801F3180 of emi/world02/area105/13, which
 * switch the same way on the same shared byte. This span wrote its own
 * literals from its original bytes: action 2, phase value 2, state 3, mode
 * mask 0x16, flag 0x77 and the selection context pair 0x1A0000/0x350000. The
 * `lbu`/increment/store reload order of state 0 matches the exact
 * stateFrontendSequence arm. A whole-payload scan of the 398 extracted `.bin`
 * payloads under out/binaries found no byte-identical copy of these 0x120
 * bytes, both unmasked and with the 11 `j`/`jal` words masked, so the clone
 * lever was declined; the payload holds neither the address word 0x801F2F54
 * nor a `jal` encoding that reaches it, so its caller sits outside the payload
 * and its empty interface stays structural.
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
      *state = 3;
    }
    break;
  case 3:
    D_80146258 ^= 0x16;
    clearUiSelectionState();
    D_8014504A = 0;
    clearSharedFlagBit(state + 0x63C, 0x77);
    func_8019FA28(0x79, 0x1A0000, 0x350000, 3);
    break;
  }
}
