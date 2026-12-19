#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into; the original reloads it for the final state byte
 * increment. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8;
 * this handler reads its word at offset 0x100. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Shared battle flag word at 0x801462EC, already bound by the shared target
 * map; this handler masks bits 0x2800 against 0x800. */
extern u32 D_801462EC; /* @source 0x801462EC @kind unknown */

/* Shared main-program effect submitter at 0x8014D8D4; its answer is not read
 * here. */
u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* Shared main-program enemy script byte helper at 0x801E2314, which selects a
 * script byte of the current enemy work record. */
void func_801E2314(u32 arg0); /* @source 0x801E2314 */

/* Shared main-executable readiness helper at 0x801E30F8; its byte answer is
 * discarded here. */
u8 func_801E30F8(void); /* @source 0x801E30F8 */

/* @source 0x800C1E34
 * @behavior Entry 2 of this overlay handler run 0x800C3244. It first tests the
 *           shared battle flag word 0x801462EC through mask 0x2800: when those
 *           bits read exactly 0x800 it submits effect id 0xC through the shared
 *           helper 0x8014D8D4. Otherwise it reads word +0x100 of the current
 *           enemy work record pointer 0x801EB4E8 and, while bit 0x2 of that
 *           word is set, derives script byte 8 through the shared helper
 *           0x801E2314, and script byte 0 when the bit is clear. Every path then
 *           calls the shared readiness helper 0x801E30F8 and increments byte 1
 *           of the work object published at the scratchpad pointer cell
 *           0x1F800044, advancing to the next byte-1 dispatch state. The
 *           0x18-byte frame only keeps $ra at 0x10 across the calls; it takes
 *           no arguments and returns nothing. The only in-image word naming
 *           this address is 0x800C324C, word 2 of its run.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateDeriveScriptAdvance(void) {
  if ((D_801462EC & 0x2800u) != 0x800u) {
    if ((FIELD_REF(u32, battleCurrentEnemyWork, 0x100u) & 0x2u) != 0) {
      func_801E2314(8);
    } else {
      func_801E2314(0);
    }
  } else {
    func_8014D8D4(0xCu);
  }
  func_801E30F8();
  g_battle_work[1]++;
}
