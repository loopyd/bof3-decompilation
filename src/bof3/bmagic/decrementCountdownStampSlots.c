#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-materialises the cell before every access
 * group that follows a store through the loaded pointer or a call, because such
 * a store may republish the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image: the
 * word published into a claimed pool slot and the byte 0xB this body counts up
 * once per claimed slot. Its role is not proven, so the name stays
 * address-anchored. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Work-slot pool based at 0x801F0710 inside this overlay image: 64 records of
 * 0x78-byte stride that resourceReserveFreeRecord at 0x801F0628 reserves and
 * that this body stamps. The original reaches each field as
 * `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` + `sb|sw %lo(ADDR)($at)`, so
 * every addressed field keeps its own flat symbol: byte +0x01, byte +0x0B and
 * the pointer word at +0x74 of one entry. */
extern u8 D_801F0711[]; /* @source 0x801F0711 @kind data */
extern u8 D_801F071B[]; /* @source 0x801F071B @kind data */
extern u8 D_801F0784[]; /* @source 0x801F0784 @kind data */

/* Shared main-RAM status byte set to 0x5D on the arm that leaves the spawn loop
 * behind. Its mode role beyond that store is not established, so the name stays
 * address-anchored. */
extern u8 D_80149333; /* @source 0x80149333 @kind data */

/* Pool reservation routine of this same overlay at 0x801F0628. It returns the
 * index of the first record whose flags byte has bit 0 clear, or 0xFF when every
 * record is occupied; this body masks the answer to a byte and skips the
 * iteration on 0xFF. */
extern u8 resourceReserveFreeRecord(void); /* @source 0x801F0628 */

/* Shared main-executable helper at 0x8015D71C. This body passes it the selectors
 * 0x101 and 0x102, the same one-argument prototype the other bmagic lifts give
 * it. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF294
 * @behavior Per-frame work-handler step of this overlay: entry 3 of the
 *           thirteen-word handler run based at 0x801F06DC that the byte-2
 *           dispatcher copies and indexes with work object byte 2. No jal word
 *           of the payload targets this address, so it takes no arguments and
 *           returns nothing. It first reads the scratchpad work-object pointer
 *           cell at 0x1F800044 once and decrements work byte 9 at byte width,
 *           testing the stored count masked to a byte with andi 0xFF before
 *           bnez, so the rest of the body runs only on the tick that countdown
 *           reaches zero. On that tick it re-reads the cell and decrements work
 *           byte 0xA the same way, testing the truncated count with beqz so the
 *           two arms split on whether that second count reached zero.
 *           When the second count is zero the body takes the exit arm: it sets the
 *           shared main-RAM byte 0x80149333 to 0x5D, stores 0x3C back into work
 *           byte 9 and stores 4 into work byte 2, each over its own read of the
 *           pointer cell, handing the byte-2 dispatcher a jump to entry 4 of the
 *           run.
 *           Otherwise it runs a loop of 0x10 iterations: each iteration calls
 *           resourceReserveFreeRecord, masks the answer to a byte against the
 *           hoisted 0xFF failure value and skips the iteration when the pool is
 *           full. A successful claim is scaled by the 0x78-byte record stride and
 *           the record is stamped: byte 0x01 is cleared, byte 0x0B receives the
 *           loop ordinal, the work-object pointer sampled before the stamps is
 *           published into record word 0x74, and shared record byte 0xB, which
 *           counts the records this tick published, is incremented over a second
 *           read of the 0x801EB4E0 cell. After the loop it re-reads the work
 *           cell and, only when work byte 0xA holds 2, invokes requestResourceSelector
 *           with 0x101; it then invokes requestResourceSelector with 0x102, re-reads the
 *           work cell to store 4 into work byte 9 and the literal 0x800 into
 *           work word 0xC, and re-reads it once more to increment work byte 2,
 *           advancing the dispatcher to the next entry of the run.
 *           The 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 - the hoisted
 *           0xFF claim failure value - and $s0 at 0x10, the loop ordinal; the
 *           countdown read of the cell is issued before frame creation. The
 *           claim, stride, stamps and count follow the statement order of the
 *           exact sibling decrementClearingStampingPublishing of magic169/03,
 *           which stamps the same fields of its own 0x78-byte pool over the same
 *           published-pointer and counter reload shape; the 0x10 iteration
 *           count, the 0x5D, 0x3C and 4 literals, the 0x800 word store, the pair
 *           of helper selectors and the byte 0xA arms come from this span's own
 *           bytes. Roles of work bytes 0xA and 0xB and of record bytes 0x0B and
 *           0x3C stay offset-anchored.
 *           Representation notes: taking the exit arm through a local pointer to
 *           the cell, as this first seed did, measured 80 of 94 instructions and
 *           368 bytes because that local shared one register with the loop arm
 *           counter and let the two closing byte 2 stores merge into one; an
 *           exit arm written as plain cell reads measured 94 of 94 instructions
 *           and 376 of 376 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountdownStampSlots(void) {
  u8 *work;
  u8 *published;
  u8 *record;
  u8 *next;
  u8 index;
  u8 i;
  u32 offset;

  if (--g_battle_work[9] == 0) {
    if (--g_battle_work[0xA] != 0) {
      for (i = 0; i < 0x10; i++) {
        index = resourceReserveFreeRecord();
        if (index == 0xFF) {
          continue;
        }
        offset = index * 0x78;
        published = battleCurrentLocalWork;
        D_801F0711[offset] = 0;
        D_801F071B[offset] = i;
        record = battleCurrentLocalWork;
        *(u32 *)&D_801F0784[offset] = (u32)published;
        record[0xB]++;
      }
      if (g_battle_work[0xA] == 2) {
        requestResourceSelector(0x101);
      }
      requestResourceSelector(0x102);
      work = g_battle_work;
      work[9] = 4;
      next = g_battle_work;
      *(u32 *)(work + 0xC) = 0x800;
      next[2]++;
    } else {
      D_80149333 = 0x5D;
      g_battle_work[9] = 0x3C;
      g_battle_work[2] = 4;
    }
  }
}
