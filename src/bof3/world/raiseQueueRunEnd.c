#include "bof3/bof3.h"

/* Shared main-RAM flag bank of the main executable, outside this overlay's
 * payload. Only its address is used, as the base argument of the shared flag
 * tester and of the shared flag setter. Splat binds the address through this
 * target's generated undefined-syms map, so no target-map row is needed. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Front-end phase byte of the shared main executable; the sibling handler
 * 0x801F4574 of this overlay gates its sound cue on the same byte and the
 * handlers that own it treat 2 as busy. This body stores 2 once, after the
 * front-end step call below. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Shared flag tester of the main executable: reports whether the flag whose
 * index is the second argument is set in the bank the first argument points at.
 * The payload only calls it, so the address stays anchored. */
s32 testSharedFlagBit(u32 bank, s32 flag); /* @source 0x8015B5D4 */

/* Shared flag setter of the same bank, the setter half of the family above. */
void setSharedFlagBit(void* bank, u8 bit_index); /* @source 0x8015B580 */

s32 addGroupedEntryQuantity(u8 group, u8 entry, u8 quantity, u8 unused); /* @source 0x801650B4 */

/* Shared main-executable resource request helper; the sibling lifts pass a
 * resource id and drop the result. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* Shared front-end entry-action request; the exact sisyou lifts call it with an
 * action id taken from their master record. */
void startFrontendAction(s32 action_id); /* @source 0x80150224 */

/* Sound-cue dispatcher of the main executable. */
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */

/* Main-executable cue dispatcher: the phase steps of this repository hand it a
 * single word cue id in the same id range as the sound cues above. */
void playMainCue(u32 cue); /* @source 0x80150284 */

/* Shared front-end helper that takes the step selector. */
void func_801BE1B0(u32 step); /* @source 0x801BE1B0 */

/* @source 0x801F5708
 * @behavior Front-end request of this overlay's tail group. It keeps the
 *           scratchpad work pointer cell 0x1F800044 in a callee-saved register
 *           for the whole body and writes it back at the end, so the sequence
 *           runs against the caller's work record. It first asks the shared
 *           flag tester testSharedFlagBit whether flag 0x79 of the main-RAM flag
 *           bank exeFlagBank is set. If set, it plays cue 1. Otherwise it asks
 *           addGroupedEntryQuantity to add one of entry 0x4B in group 1.
 *           Failure plays cue 3. Success sets flag 0x79 through setSharedFlagBit, requests
 *           resource 1 through selectActiveWorkSequence, requests front-end entry action
 *           0x22 through startFrontendAction and queues sound cue 0x106 through
 *           queueFrontendCue. All paths join: the shared front-end helper func_801BE1B0 runs the
 *           step selector 0xD, the front-end phase byte D_80143BB0 is set to 2,
 *           and the saved scratchpad work pointer is written back. Takes no
 *           arguments and returns nothing; the 0x20-byte frame keeps $s0, $s1
 *           and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void raiseQueueRunEnd(
    void) {
  u8* bank;
  u8* saved;
  s32 result;
  u32 cue;

  bank = &exeFlagBank;
  saved = SPAD_PTR_SLOT(u8, 0x44u);
  result = testSharedFlagBit((u32)bank, 0x79);
  cue = 1;
  if (result != 0) {
    goto playCue;
  }
  result = addGroupedEntryQuantity(1, 0x4B, 1, 0);
  cue = 3;
  if (result != 0) {
    setSharedFlagBit(bank, 0x79);
    selectActiveWorkSequence(1);
    startFrontendAction(0x22);
    queueFrontendCue(0x106);
  } else {
  playCue:
    playMainCue(cue);
  }
  func_801BE1B0(0xD);
  D_80143BB0 = 2;
  SPAD_PTR_SLOT(u8, 0x44u) = saved;
}
