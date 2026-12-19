#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. The stores
 * through the loaded pointer may alias the cell, so the original re-materialises
 * the address with its own `lui` / `lw` pair at each read. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle target byte at 0x80146384 in main executable RAM, outside this
 * overlay image. Bit 0x40 selects which roster this body walks: set for the
 * eight enemy selectors 3 through 10, clear for the three party selectors 0
 * through 2, the same split the exact sibling stateEligibleBattlerInitialize
 * performs. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Byte table at 0x800B6BF0 in executable RAM, outside this overlay image. Each
 * of the three inner ordinals selects one entry with an indexed byte load, and
 * that entry is the first argument of the selection helper below. */
extern u8 D_800B6BF0[]; /* @source 0x800B6BF0 @kind data */

/* Action-slot pool at 0x801EC330 in main RAM: 0x78-byte stride. The original
 * reaches each field through its own flat symbol - `lui $at,%hi(SYM)`,
 * `addu $at,$at,slot*0x78`, store `%lo(SYM)($at)` - with the scaled index in
 * one register shared by all five stores, so every addressed field keeps its
 * own address-anchored name: the kind byte at +0x04, the bytes at +0x09, +0x0A
 * and +0x0B and the work-object pointer word at +0x74. */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 D_801EC33A[]; /* @source 0x801EC33A @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable availability test, passed an unsigned byte and
 * consumed as an unsigned byte: nonzero skips the selector. */
extern u8 checkBattlerInactiveFlag4000(u8 selector); /* @source 0x801DB524 */

/* Shared main-executable selection helper at 0x800AED5C. It takes the table
 * entry the inner ordinal selects plus the selector and reports a byte result;
 * only that truncated result is used, as the arm guard of the claim. */
extern u32 func_800AED5C(u32 arg0, u32 arg1); /* @source 0x800AED5C */

/* Action-slot allocator at 0x801E590C, outside this overlay image. Both arms
 * pass class 1 and mode 2 and truncate the returned index to a byte before
 * scaling it by the 0x78-byte stride. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* @source 0x801EEF8C
 * @behavior Work-byte-1 state 2 of this overlay: entry 2 of the four-word code
 *           pointer run at 0x801EEC04 that the dispatcher at 0x801EEC14 calls
 *           through work-object byte 1, so no jal word in the payload names
 *           this span. It reads the scratchpad work pointer cell at 0x1F800044
 *           and returns at once while work byte 0xB is nonzero. Otherwise it
 *           walks the roster the shared target byte at 0x80146384 selects: with
 *           bit 0x40 set the eight enemy selectors 3 through 10, otherwise the
 *           three party selectors 0 through 2. A selector whose availability
 *           test at 0x801DB524 answers nonzero is skipped. For every available
 *           selector it walks three inner ordinals; each calls the selection
 *           helper 0x800AED5C with the byte table entry at 0x800B6BF0 that the
 *           ordinal selects and the selector, truncates the answer to a byte
 *           and takes the arm that answer names. Both arms claim an action slot
 *           through 0x801E590C with class 1 and mode 2, truncate the index to a
 *           byte, skip the slot when the claim reports 0xFF, scale the index by
 *           the 0x78-byte stride and publish the work-object pointer read from
 *           0x1F800044 into slot word 0x74; the truthy arm stamps the inner
 *           counter plus four into slot byte 0x04, the falsy arm stamps eight.
 *           Both then join: slot byte 0x09 takes the zero-extended inner ordinal
 *           times five plus one, slot byte 0x0B takes the selector, slot byte
 *           0x0A takes the ordinal times twelve, and work byte 0xB is
 *           incremented through its own cell read as the claim count. After
 *           either walk it increments work byte 1 through a final cell read so
 *           the dispatcher moves to state 3. Takes no arguments, returns nothing
 *           and writes no other state. The 0x28-byte frame keeps $ra at 0x24 and
 *           $s4 to $s0 at 0x20 to 0x10 across the calls, the 0xFF sentinel in
 *           $s4 on the enemy walk and in $s3 on the party walk, the selector
 *           plus three of the enemy walk in $s3, the outer index in $s2, the raw
 *           inner counter in $s1 and its zero-extended ordinal in $s0.
 *           Representation notes: both walks written with `for` counters and a
 *           plain `u8` inner counter measured 104 of 187 instructions; writing
 *           the inner loop as a `do`/`while` measured 100 of 187 and 736 bytes;
 *           a `u32` inner counter with a `u8` ordinal measured 115 of 187; a
 *           `u8` inner counter with a `u32` ordinal assigned `count & 0xFF`
 *           measured 149 of 187 with every remaining difference a register
 *           spelling, and scaling the claimed index with the shift chain.
 *           `slot << 4`, then `-= slot`, then `<<= 3` in place of `slot * 0x78`
 *           measured 187 of 187 instructions and 748 of 748 bytes, which is
 *           this candidate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queuePerEligibleSlots(void) {
  u8 *published;
  u8 *queued;
  u8 index;
  u8 count;
  u32 ordinal;
  u8 slot;
  u32 offset;

  if (g_battle_work[0xB] != 0) {
    return;
  }
  if ((D_80146384 & 0x40) != 0) {
    index = 0;
    do {
      if (checkBattlerInactiveFlag4000((u8)(index + 3)) == 0) {
        for (count = 0; count < 3; count++) {
          ordinal = count & 0xFF;
          if ((u8)func_800AED5C(D_800B6BF0[ordinal], (u8)(index + 3)) != 0) {
            slot = (u8)func_801E590C(1u, 2u);
            if (slot == 0xFF) {
              continue;
            }
            offset = slot << 4;
            offset -= slot;
            offset <<= 3;
            published = g_battle_work;
            D_801EC334[offset] = count + 4;
          } else {
            slot = (u8)func_801E590C(1u, 2u);
            if (slot == 0xFF) {
              continue;
            }
            offset = slot << 4;
            offset -= slot;
            offset <<= 3;
            published = g_battle_work;
            D_801EC334[offset] = 8;
          }
          D_801EC339[offset] = ordinal * 5 + 1;
          actionSlotSelectorTable[offset] = index + 3;
          D_801EC33A[offset] = ordinal * 12;
          queued = g_battle_work;
          *(u32 *)&actionSlotPointerTable[offset] = (u32)published;
          queued[0xB]++;
        }
      }
      index++;
    } while (index < 8);
  } else {
    index = 0;
    do {
      if (checkBattlerInactiveFlag4000(index) == 0) {
        for (count = 0; count < 3; count++) {
          ordinal = count & 0xFF;
          if ((u8)func_800AED5C(D_800B6BF0[ordinal], index) != 0) {
            slot = (u8)func_801E590C(1u, 2u);
            if (slot == 0xFF) {
              continue;
            }
            offset = slot << 4;
            offset -= slot;
            offset <<= 3;
            published = g_battle_work;
            D_801EC334[offset] = count + 4;
          } else {
            slot = (u8)func_801E590C(1u, 2u);
            if (slot == 0xFF) {
              continue;
            }
            offset = slot << 4;
            offset -= slot;
            offset <<= 3;
            published = g_battle_work;
            D_801EC334[offset] = 8;
          }
          D_801EC339[offset] = ordinal * 5 + 1;
          actionSlotSelectorTable[offset] = index;
          D_801EC33A[offset] = ordinal * 12;
          queued = g_battle_work;
          *(u32 *)&actionSlotPointerTable[offset] = (u32)published;
          queued[0xB]++;
        }
      }
      index++;
    } while (index < 3);
  }
  g_battle_work[1]++;
}
