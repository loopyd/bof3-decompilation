#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-materialises the cell before every access
 * group that follows a store through the loaded pointer, because such a store
 * may republish the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared readiness helper of the main executable. It is called here with no
 * arguments and its returned byte is not used; only the call itself is part of
 * this step. */
extern u8 stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* @source 0x801EF1F4
 * @behavior Per-frame work-handler step of this overlay: entry 2 of the
 *           thirteen-word handler run based at 0x801F06DC that the byte-2
 *           dispatcher copies and indexes with work object byte 2. No jal word
 *           of the payload targets this address, so it takes no arguments and
 *           returns nothing. It first invokes the shared readiness helper
 *           stepActiveWorkSequence with no arguments and discards the answer, then reads
 *           the scratchpad work-object pointer cell at 0x1F800044 once and adds
 *           0xC to work byte 0xB at byte width (lbu / addiu 0xC / sb). Through a
 *           second cell read it decrements work byte 9 at byte width and tests
 *           the stored count masked to a byte, so the rearm arm runs only on the
 *           tick that countdown reaches zero; the guard masking the kept
 *           register with andi 0xFF before bnez rather than reloading the byte.
 *           On that tick it re-reads the cell to store 0x1E back into work byte
 *           9, re-reads it again to store 3 into work byte 0xA, and re-reads it
 *           once more to increment work byte 2, advancing the byte-2 dispatcher
 *           to the next entry of the run. The 0x18-byte frame keeps only $ra at
 *           0x10 across the call. The roles of work bytes 2, 9, 0xA and 0xB are
 *           not established beyond what this body does to them, so they stay
 *           offset-anchored, and 0xC, 0x1E and 3 are written as the literal
 *           constants they are. The statement order, the cell reload points and
 *           the countdown-first guard shape follow the exact sibling
 *           stateCountDownPlus, which adds 0xC to work byte 0xB and counts work
 *           byte 9 down the same way; the call, the 0x1E rearm, the byte 0xA
 *           store of 3 and the rearm values come from this span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateGrowCountdownRearm(void) {
  u8 *work;

  stepActiveWorkSequence();
  work = g_battle_work;
  work[0xB] += 0xC;
  if (--g_battle_work[9] == 0) {
    g_battle_work[9] = 0x1E;
    g_battle_work[0xA] = 3;
    g_battle_work[2]++;
  }
}
