#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * body reads the cell once per claim for the published work pointer and once
 * more for the trailing work byte 0xB count, the second of which may alias the
 * first. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Work-slot pool at 0x801EFA14 inside this overlay image: 32 records of
 * 0x78-byte stride, the same pool the target's exact lift
 * resourceReserveFreeRecord scans through its flags byte. This body writes
 * record byte 0x01, byte 0x09, byte 0x0B and the work pointer word at 0x74,
 * each reached as `lui $at,%hi(ADDR)` + `addu $at,$at,slot*0x78` +
 * `sb|sw %lo(ADDR)($at)` rather than through one shared record base, so every
 * addressed field keeps its own flat symbol; the target's generated
 * undefined_syms_auto.txt binds all four. The record byte 0x01 is zeroed here,
 * the flags byte the pool allocator tests is the byte before it. */
extern u8 D_801EFA15[]; /* @source 0x801EFA15 @kind data */
extern u8 D_801EFA1D[]; /* @source 0x801EFA1D @kind data */
extern u8 D_801EFA1F[]; /* @source 0x801EFA1F @kind data */
extern u8 D_801EFA88[]; /* @source 0x801EFA88 @kind data */

/* Unsigned byte table of this overlay at 0x801EF9E8, the destination table the
 * payload's own map already binds as its textbin head. The body indexes it with
 * the loop counter and adds the low bit of the random draw plus one, so each
 * claimed record gets its own base value; bound by the target's generated
 * undefined_syms_auto.txt. */
extern u8 seedCountdownBaseTable[]; /* @source 0x801EF9E8 @kind data */

/* Claimed-record allocator of this overlay at 0x801EF934, whose exact lift
 * returns the index of the first pool record whose flags byte has bit 0 clear
 * or 0xFF once all 32 are occupied, the value this body tests. It sits behind a
 * jal word in the original, so the declaration keeps an extern prototype. */
extern u8 resourceReserveFreeRecord(void); /* @source 0x801EF934 */

/* PsyQ C runtime at 0x8017E3D4, bound by the target's generated
 * undefined_funcs_auto.txt. Only the low bit of the answer is used, as part of
 * the one-based countdown value written into record byte 0x09. */
extern int rand(void);

/* @source 0x801EEE50
 * @behavior Slot seeding step of this overlay: the body walks the loop counter
 *           from zero while it stays below 0x18 and, for every pass, asks the
 *           pool allocator resourceReserveFreeRecord for one record index. It
 *           truncates the answer to a byte and skips the pass when that index
 *           is 0xFF, the no-free-record answer. For a claimed index it scales
 *           the index by the 0x78-byte record stride and, in that order, clears
 *           record byte 0x01, stores the truncated loop counter into record
 *           byte 0x0B, publishes the scratchpad work pointer read from the cell
 *           at 0x1F800044 into the record word at 0x74, and stores the one-based
 *           countdown `seedCountdownBaseTable[counter] + (rand() & 1) + 1` into record
 *           byte 0x09; it then re-reads the pointer cell and increments the
 *           record byte 0xB count the previous store may have republished. After
 *           the loop it seeds work byte 9 with 8 and increments work byte 1
 *           through two separate cell reads. Takes no arguments and returns
 *           nothing; the 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 and $s0
 *           at 0x10 because the record offset survives the allocator and rand
 *           calls. The slot claim, the 0x78-byte stride and the pool record
 *           fields follow the statement order of the exact sibling
 *           resourceClaimRecordBatch, which claims, stamps and counts the same
 *           record; every literal, loop bound, table and callee of this span
 *           comes from its own bytes. The random table byte and the record
 *           bytes keep their offset-anchored roles because nothing in this
 *           span establishes them.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPoolSlots(void) {
  u8 index;
  u8 slot;
  u32 offset;
  u8 *work;
  u8 *counter;

  for (index = 0; index < 0x18; index++) {
    slot = resourceReserveFreeRecord();
    if (slot != 0xFF) {
      offset = slot * 0x78;
      work = g_battle_work;
      D_801EFA15[offset] = 0;
      D_801EFA1F[offset] = index;
      *(u8 **)(D_801EFA88 + offset) = work;
      D_801EFA1D[offset] = seedCountdownBaseTable[index] + (rand() & 1) + 1;
      counter = g_battle_work;
      counter[0xB]++;
    }
  }
  g_battle_work[9] = 8;
  g_battle_work[1]++;
}
