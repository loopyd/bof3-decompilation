#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-materialises the cell before every access
 * group that follows a store through the loaded pointer or a call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared per-frame counter at 0x80143E6C in main RAM: bit 0 picks the sign of
 * the offset the cursor pair swings through, and the low three bits gate the
 * slot-queueing arm, the same every-eighth-frame gate the queueing spawners of
 * this family use. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image. Its
 * words 0x34 and 0x38 anchor the cursor pair and its byte 0xB counts the records
 * published into the pool; the word published into a claimed slot is this
 * pointer itself. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Work-slot pool based at 0x801F0710 inside this overlay image: 64 records of
 * 0x78-byte stride that resourceReserveFreeRecord at 0x801F0628 reserves and
 * that this body stamps. The original reaches each field as
 * `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` + `sb|sw %lo(ADDR)($at)`, so
 * every addressed field keeps its own flat symbol. */
extern u8 D_801F0711[]; /* @source 0x801F0711 @kind data */
extern u8 D_801F071B[]; /* @source 0x801F071B @kind data */
extern u8 D_801F0784[]; /* @source 0x801F0784 @kind data */

/* Shared main-RAM halfword at 0x80149328, published as half the countdown when
 * work byte 9 is odd and as 0 otherwise, and cleared again when the countdown
 * reaches zero. Its role beyond those publishes is not established, so the name
 * stays address-anchored. */
extern u16 counter1; /* @source 0x80149328 @kind data */

/* Pool reservation routine of this same overlay at 0x801F0628. It returns the
 * index of the first record whose flags byte has bit 0 clear, or 0xFF when every
 * record is occupied; this body masks the answer to a byte and skips the
 * iteration on 0xFF. */
extern u8 resourceReserveFreeRecord(void); /* @source 0x801F0628 */

/* Shared main-executable helper at 0x8015D71C, invoked here with the selector
 * 0x102. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF6B8
 * @behavior Per-frame work-handler step of this overlay: entry 6 of the
 *           thirteen-word handler run based at 0x801F06DC that the byte-2
 *           dispatcher copies and indexes with work object byte 2. No jal word
 *           of the payload targets this address, so it takes no arguments and
 *           returns nothing. Bit 0 of the shared frame counter at 0x80143E6C
 *           picks the sign of the offset word 0xC the work object carries: on a
 *           set bit the object's cursor word 0x34 becomes the shared record word
 *           0x34 plus that offset and cursor word 0x38 becomes record word 0x38
 *           minus it, and on a clear bit both terms invert, so the pair swings
 *           through the record's cursor position along one diagonal and back on
 *           the next frame. Each arm reads the record pointer and the pointer
 *           cell once, the offset word once per cursor word, and keeps no local
 *           shared between the pairs.
 *           It then re-reads the shared frame counter and, only when its low
 *           three bits are clear, invokes requestResourceSelector with 0x102 and runs a
 *           loop of 0x10 iterations: each iteration calls
 *           resourceReserveFreeRecord, masks the answer to a byte against the
 *           hoisted 0xFF failure value and skips the iteration when the pool is
 *           full. A successful claim is scaled by the 0x78-byte record stride and
 *           the record is stamped: byte 0x01 is cleared, byte 0x0B receives the
 *           loop ordinal, the shared record pointer sampled before the stamps is
 *           published into record word 0x74, and record byte 0xB is incremented
 *           over a second read of the 0x801EB4E0 cell.
 *           Next it reads the scratchpad work-object pointer cell at 0x1F800044
 *           once and, when work byte 9 is odd, publishes half that countdown
 *           value (a logical shift right of one) into the shared halfword at
 *           0x80149328 and 0 otherwise. Finally it reads the cell again,
 *           decrements work byte 9 at byte width and tests the stored count
 *           masked to a byte; on zero it clears the shared halfword at
 *           0x80149328, stores 8 back into work byte 9 and increments work byte 2
 *           over a fresh cell read, advancing the dispatcher to the next entry of
 *           the run.
 *           The 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 - the hoisted
 *           0xFF claim failure value - and $s0 at 0x10, the loop ordinal; the
 *           frame-counter load is issued before frame creation. The parity
 *           projection, its per-word offset reloads and the countdown width
 *           follow the exact sibling copyFrameParityDelta, which carries the same
 *           signed cursor projection without the queueing gate; the claim, stride
 *           and stamps follow the exact sibling decrementClearingStampingPublishing
 *           of magic169/03. The 0x102 selector, the low-three-bit gate, the halved
 *           publish into 0x80149328, the clear on the zero arm and the 8 rearm
 *           come from this span's own bytes. Roles of work bytes 9 and 0xC and of
 *           the shared halfword stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectFrameParityHalved(void) {
  u8 *record;
  u8 *work;
  u8 *published;
  u8 *counter;
  u8 index;
  u8 i;
  u32 offset;
  u8 count;

  if (D_80143E6C & 1u) {
    record = battleCurrentLocalWork;
    work = g_battle_work;
    *(s32 *)(work + 0x34) = *(s32 *)(record + 0x34) + *(s32 *)(work + 0xC);
    *(s32 *)(work + 0x38) = *(s32 *)(record + 0x38) - *(s32 *)(work + 0xC);
  } else {
    record = battleCurrentLocalWork;
    work = g_battle_work;
    *(s32 *)(work + 0x34) = *(s32 *)(record + 0x34) - *(s32 *)(work + 0xC);
    *(s32 *)(work + 0x38) = *(s32 *)(record + 0x38) + *(s32 *)(work + 0xC);
  }

  if ((D_80143E6C & 7u) == 0) {
    requestResourceSelector(0x102);
    for (i = 0; i < 0x10; i++) {
      index = resourceReserveFreeRecord();
      if (index == 0xFF) {
        continue;
      }
      offset = index * 0x78;
      published = battleCurrentLocalWork;
      D_801F0711[offset] = 0;
      D_801F071B[offset] = i;
      counter = battleCurrentLocalWork;
      *(u32 *)&D_801F0784[offset] = (u32)published;
      counter[0xB]++;
    }
  }

  count = g_battle_work[9];
  if (count & 1) {
    counter1 = count >> 1;
  } else {
    counter1 = 0;
  }

  if (--g_battle_work[9] == 0) {
    counter1 = 0;
    g_battle_work[9] = 8;
    g_battle_work[2]++;
  }
}
