#include "bof3/battle/battle03_internal.h"

extern int rand(void);

/* @source 0x801DFA60
 * @behavior Index 0 of the local byte-2 handler table localSubmissionHandlers dispatched by
 * dispatchLocalSubmission. Runs the second local readiness helper
 * localReadyOrHelper2 for its side effects and drops its result, then counts down
 * the scratch work byte at +0x09 and returns while it is nonzero. Once that
 * countdown expires it asks the gate func_800A8F58 for its low byte and, while the
 * gate stays clear, reads the unsigned chance byte at +0xAA of the publishedWorkRecordState
 * record and rolls `rand() % 100` against it; a roll below the chance raises bit
 * 0x80 of the battle global halfword 0x801462E8 (the flag resolveDamageNegation reads to
 * return full damage instead of running its own percent roll) and submits effect
 * variant 3, while a roll at or above the chance submits variant 2 instead. A set
 * gate low byte skips the roll and submits variant 3. Both cases then submit
 * effect variant 4, reload the scratch work pointer and increment scratch work
 * byte +0x02, which advances the local byte-2 dispatch to
 * raiseFlag4AndUpdateWhenLocalReady.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callLocalSubmitRolled(void) {
  u8   chance;
  u8*  record;
  u16* flags;
  u32  kind;

  localReadyOrHelper2();
  if (--D_1F800044->unk_09 != 0u) {
    return;
  }
  if (func_800A8F58() != 0u) {
    kind = 3u;
  } else {
    record = (u8*)publishedWorkRecordState;
    chance = record[0xAA];
    if (rand() % 100 < chance) {
      flags = (u16*)&BATTLE_GLOBAL_HALF_62E8;
      *flags |= 0x80u;
      kind = 3u;
    } else {
      kind = 2u;
    }
  }
  submitCurrentWorkEffect(kind);
  submitCurrentWorkEffect(4u);
  D_1F800044->unk_02++;
}
