#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Record pool based at 0x801F03BC inside this overlay image: 32 records of
 * 0x78-byte stride that resourceClaimFreeRecord scans and that the sweep at
 * 0x801EEC14 walks. The original reaches each stamped field through its own
 * flat symbol - `lui $at,%hi(SYM)`, `addu $at,$at,slot*0x78`, store
 * `%lo(SYM)($at)` - with the scaled index in one register shared by all four
 * accesses, so every addressed field keeps its own address-anchored name: the
 * byte at +0x01, the bytes at +0x09 and +0x0B and the pointer word at +0x74. */
extern u8 D_801F03BD[]; /* @source 0x801F03BD @kind data */
extern u8 D_801F03C5[]; /* @source 0x801F03C5 @kind data */
extern u8 D_801F03C7[]; /* @source 0x801F03C7 @kind data */
extern u8 D_801F0430[]; /* @source 0x801F0430 @kind data */

/* This overlay's pool allocator at 0x801F02D4, exact as
 * resourceClaimFreeRecord: it returns the index of the first record whose flags
 * byte has bit 0 clear and sets that bit, or 0xFF when every record is taken. */
extern u8 resourceClaimFreeRecord(void); /* @source 0x801F02D4 */

/* Shared main-executable helper at 0x8015D71C, called once per claimed record
 * with the selector 0x100. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEE8C
 * @behavior Work-byte-1 state 1 of this overlay: entry 1 of the four-word code
 *           pointer run at 0x801EEC04 that the dispatcher at 0x801EEC14 calls
 *           through work-object byte 1, so no jal word in the payload names
 *           this span. It decrements work byte 9 modulo 256 and returns at once
 *           while that byte is still nonzero. On zero it walks sixteen slots:
 *           each step calls the shared helper 0x8015D71C with selector 0x100
 *           and claims one record through resourceClaimFreeRecord, truncating
 *           the answer to a byte and skipping a claim that reports 0xFF. For
 *           every claimed record it scales the index by the 0x78-byte record
 *           stride, clears the byte at +0x01, stamps the loop counter into the
 *           byte at +0x0B, stamps counter times four plus eight into the byte
 *           at +0x09, publishes the scratchpad work pointer read at 0x1F800044
 *           into the word at +0x74 over a second cell read, and counts the
 *           claim in work byte 0xB. After the sixteen steps it increments work
 *           byte 1 through its own cell read so the dispatcher moves to state 2.
 *           Takes no arguments, returns nothing and writes no other state. The
 *           0x20-byte frame keeps $ra at 0x18 and $s1 at 0x14 and $s0 at 0x10
 *           across the two calls, the 0xFF sentinel lives in $s1 and the loop
 *           counter in $s0. Representation notes: the byte at +0x09 written as
 *           `(count << 2) + 8` measured 60 of 64 instructions and 252 bytes,
 *           because the compiler dropped the counter's zero-extension when only
 *           the low byte of the shifted result is stored; the multiply form
 *           `count * 4 + 8` keeps that `andi $v0,$s0,0xff` and measured 64 of 64
 *           and 256 of 256 bytes, which is this candidate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queuePoolRecords(void) {
  u8 *published;
  u8 *queued;
  u8 slot;
  u8 count;
  u32 offset;

  if (--g_battle_work[9] == 0) {
    for (count = 0; count < 0x10; count++) {
      requestResourceSelector(0x100);
      slot = resourceClaimFreeRecord();
      if (slot != 0xFF) {
        offset = slot * 0x78;
        published = g_battle_work;
        D_801F03BD[offset] = 0;
        D_801F03C7[offset] = count;
        D_801F03C5[offset] = count * 4 + 8;
        queued = g_battle_work;
        *(u32 *)&D_801F0430[offset] = (u32)published;
        queued[0xB]++;
      }
    }
    g_battle_work[1]++;
  }
}
