#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. A byte store
 * through the loaded pointer may alias the cell, so the original re-reads the
 * cell between the two work-byte groups, and each read is its own `lui` / `lw`
 * pair. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared published record at 0x8014637C in main executable RAM, outside this
 * overlay's image: this body writes byte 0x29 of it. The sibling lifts of this
 * target declare it as the published-object pointer. */
extern u8 *D_8014637C; /* @source 0x8014637C @kind data */

/* Shared battle target byte at 0x80146384: bit 0x40 selects the eight enemy
 * selectors 3 through 10, clear selects the three party selectors 0 through 2,
 * the same split the exact sibling stateEligibleBattlerInitialize performs. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* First bytes of the two battler record pools this body stamps, outside this
 * overlay image: the stride-0x118 enemy records at 0x801EB659 and the
 * stride-0x140 party records at 0x80145EB9, the same pair the exact sibling
 * stateEligibleBattlerInitialize stamps. */
extern u8 partyRecordStateTable[]; /* @source 0x80145EB9 @kind data */
extern u8 D_801EB659[]; /* @source 0x801EB659 @kind data */

/* Shared battle work record at 0x801EB4E0 in main executable RAM. This body
 * decrements its claim count byte 0xB before calling the helper below. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-executable availability test, passed an unsigned byte and
 * consumed as an unsigned byte: nonzero means the selector is skipped. */
extern u8 checkBattlerInactiveFlag4000(u8 selector); /* @source 0x801DB524 */

/* Shared main-executable helper at 0x801E5988, the no-argument release helper
 * the countdown-expire handlers of the bmagic overlay family call after they
 * decrement the shared record's byte 0xB. */
extern void func_801E5988(void); /* @source 0x801E5988 */

/* @source 0x801EF67C
 * @behavior Work-byte-1 state 8 of this overlay: word 8 of the work-step
 *           handler run at 0x801F0388 that the dispatcher at 0x801EF2D8 calls
 *           through work-object byte 1, so no jal word in the payload names
 *           this span. It reads the scratchpad work pointer cell at 0x1F800044
 *           and, while work byte 9 is nonzero, subtracts two from that byte at
 *           byte width. It then re-reads the cell and decrements work byte 0xA
 *           modulo 256, returning at once while that byte is still nonzero. On
 *           zero it stamps byte 0x29 of the record published at 0x8014637C with
 *           four, then walks the roster the shared target byte at 0x80146384
 *           selects: with bit 0x40 set the eight enemy selectors 3 through 10
 *           at stride 0x118 in 0x801EB659, otherwise the three party selectors
 *           0 through 2 at stride 0x140 in 0x80145EB9, skipping every selector
 *           whose availability test at 0x801DB524 answers nonzero and stamping
 *           byte 0x29 of each available record with four. It then decrements
 *           byte 0xB of the shared record reached through 0x801EB4E0 and calls
 *           the helper at 0x801E5988. Takes no arguments, returns nothing and
 *           writes no other state. The 0x20-byte frame keeps $ra at 0x1C and
 *           $s2, $s1 and $s0 at 0x18, 0x14 and 0x10 across the call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateReleaseBattlerRecords(void) {
  u8 index;
  s32 offset;

  if (g_battle_work[9] != 0) {
    g_battle_work[9] -= 2;
  }
  if (--g_battle_work[0xA] == 0) {
    D_8014637C[0x29] = 4;
    if ((D_80146384 & 0x40) != 0) {
      index = 0;
      do {
        if (checkBattlerInactiveFlag4000((u8)(index + 3)) == 0) {
          offset = index * 0x118;
          D_801EB659[offset] = 4;
        }
        index++;
      } while (index < 8);
    } else {
      index = 0;
      do {
        if (checkBattlerInactiveFlag4000(index) == 0) {
          offset = index * 0x140;
          partyRecordStateTable[offset] = 4;
        }
        index++;
      } while (index < 3);
    }
    battleCurrentLocalWork[0xB]--;
    func_801E5988();
  }
}
