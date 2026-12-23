#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into: declared as a named symbol so each load folds to lui plus
 * an offset load (lui $vX,0x1F80 / lw $vX,0x44($vX)), and because a store
 * through the loaded pointer may republish the cell the original re-reads it
 * after the countdown arm, after the helper calls and before the closing byte
 * clear. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8;
 * this payload's exact step publisher 0x800C1CDC already reads the same cell.
 * Its word at offset 0xE8 holds the pointer that this body reads an unsigned
 * halfword from on the zero-countdown arm. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Shared battle byte at 0x80146384 in main RAM, outside this overlay image and
 * bound through this target's generated undefined-syms map. This body forwards
 * it unchanged to shared helper 0x800A9820. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Shared main-executable effect submitter at 0x801E52F0, bound through this
 * target's generated undefined-funcs map. It takes the unsigned halfword effect
 * id this body loads from the current enemy work record word 0xE8. */
extern void func_801E52F0(u16 effect_id); /* @source 0x801E52F0 */

/* Shared main-executable helper at 0x800A9820, bound through this target's
 * generated undefined-funcs map. It receives the shared battle byte at
 * 0x80146384; its role beyond that argument stays unestablished. */
extern void markBattlerTargetReady(u8 value); /* @source 0x800A9820 */

/* Shared main-executable flag-and-slot helper at 0x801E5704, bound through
 * this target's generated undefined-funcs map; this body calls it with no
 * arguments and discards its result. */
extern void func_801E5704(void); /* @source 0x801E5704 @kind function */

/* Shared main-executable readiness helper at 0x801E30F8, the helper this
 * target's exact sibling at 0x800C1A98 also ends with; it returns an unsigned
 * byte that this body discards. */
extern u8 func_801E30F8(void); /* @source 0x801E30F8 */

/* @source 0x800C1980
 * @behavior Overlay work-state handler: the payload's only in-image word that
 *           names it is 0x800C2068, entry 1 of the byte-2 dispatch run based at
 *           the interior word 0x800C2064 of the reviewed row stepDispatchTable (the
 *           same word is entry 13 of the byte-1 run based at 0x800C2034), so
 *           no jal in the payload names it. It loads the work-record pointer
 *           published at the scratchpad pointer cell 0x1F800044, decrements
 *           that record's unsigned byte 9 in place and tests the stored byte
 *           truncated to eight bits, so the guarded arm runs only when the
 *           countdown reaches zero. On zero it reads the current enemy work
 *           record pointer at 0x801EB4E8, takes that record's word 0xE8 pointer,
 *           loads its unsigned halfword 0 and submits that id through the
 *           shared submitter 0x801E52F0. It then re-reads the work pointer
 *           cell and adds work word 0xC to work word 0x34, storing the sum in
 *           the branch delay slot and comparing it against work word 0x18.
 *           When the sum equals that target word it forwards shared battle
 *           byte 0x80146384 to shared helper 0x800A9820, calls shared
 *           flag-and-slot helper 0x801E5704 with no arguments, re-reads the
 *           work pointer cell, increments work byte 1 at byte width, reloads
 *           the cell for the closing clear, subtracts 0x30000 from work word
 *           0x18 and clears byte 2 through the reloaded pointer. Every path ends by calling shared readiness helper
 *           0x801E30F8, whose return value stays in $v0 at the epilogue. The
 *           0x18-byte frame keeps only $ra at 0x10 across the calls; the body
 *           takes no arguments and writes no other state. The countdown and
 *           effect-submit shape follows the exact boss lift at 0x800C1F0C, and
 *           the cursor-and-target step shape follows this target's exact
 *           sibling at 0x800C1A98; this span's own bytes supply the sum
 *           direction, the 0x30000 target step, the two shared helper calls
 *           and the byte-1 advance. Roles of work bytes 1, 2, 9 and words 0xC,
 *           0x18, 0x34 stay offset-anchored; only their widths, reload points
 *           and the stored values are established here.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownEffectAdvance(void) {
  u8 *timer;
  u8 *cursor;
  u8 *advance;
  u8 *clear;
  s32 delta;

  timer = D_1F800044;
  if (--timer[9] == 0) {
    func_801E52F0(FIELD_REF(u16, FIELD_REF(u8 *, battleCurrentEnemyWork, 0xE8u), 0u));
  }
  cursor = D_1F800044;
  delta = *(s32 *)(cursor + 0x34) + *(s32 *)(cursor + 0xC);
  *(s32 *)(cursor + 0x34) = delta;
  if (delta == *(s32 *)(cursor + 0x18)) {
    markBattlerTargetReady(D_80146384);
    func_801E5704();
    advance = D_1F800044;
    advance[1] = (u8)(advance[1] + 1);
    clear = D_1F800044;
    *(s32 *)(advance + 0x18) -= 0x30000;
    clear[2] = 0;
  }
  func_801E30F8();
}
