#include "bof3/bof3.h"

/* Shared key byte of the main executable whose value the third byte of the
 * record table must equal. It is read through a pointer once per record, so it
 * stays volatile. */
extern volatile u8 recordGameModeTable; /* @source 0x80145E98 @kind unknown */

/* Shared main-RAM flag bank the claim tests and toggles through the two flag
 * helpers below. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Record table of this payload at 0x801F3CEC: three 4-byte entries whose bytes
 * 0 and 1 are the two arguments to match, byte 2 the key byte the entry
 * requires and byte 3 the flag index the claim toggles. Addressed as four byte
 * symbols one apart so every byte keeps its own base. */
extern u8 D_801F3CEC[]; /* @source 0x801F3CEC @kind data */
extern u8 D_801F3CED[]; /* @source 0x801F3CED @kind data */
extern u8 D_801F3CEE[]; /* @source 0x801F3CEE @kind data */
extern u8 D_801F3CEF[]; /* @source 0x801F3CEF @kind data */

/* Box table of this payload at 0x801F3CF8, indexed by the record index: three
 * 4-byte entries holding the first column, the first row, the one past the last
 * column and the one past the last row of the box the claim has to find empty.
 * One record type keeps a single table base, which is the address form the
 * original emits for all four fields. */
typedef struct ClaimBox {
  u8 firstCol;
  u8 firstRow;
  u8 lastCol;
  u8 lastRow;
} ClaimBox;

extern ClaimBox D_801F3CF8[]; /* @source 0x801F3CF8 @kind data */

/* Local record probe of this target: it returns the index of the first live
 * record near the point its two coordinate arguments describe, or -1 when none
 * matches, and the original passes both word arguments to it unchanged. */
extern s8 queryLiveRecordIndex(s32 x, s32 y); /* @source 0x801F34F8 @kind function */

/* Shared flag helpers and cue dispatcher of the main executable: 0x8015B5D4
 * tests one bit of a flag bank, 0x8015B5F4 toggles one bit, 0x8015DF18 queues a
 * sound cue and 0x8019ABB0 is the routine this claim finishes with. */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1);  /* @source 0x8015B5D4 */
extern void func_8015B5F4(u32 arg0, s32 arg1); /* @source 0x8015B5F4 */
extern void queueFrontendCue(u16 cue);            /* @source 0x8015DF18 */
extern void func_8019ABB0(s32 arg0);           /* @source 0x8019ABB0 */

/* @source 0x801F3350
 * @behavior Overlay callback taking two byte arguments, which it masks to
 *           bytes before it scans the three 4-byte records of this payload's
 *           table at 0x801F3CEC for the first record whose bytes 0 and 1 equal
 *           the two arguments and whose byte 2 equals the shared key byte
 *           0x80145E98. A search that finds no record returns 0.
 *           For the matched record it walks the box the same record index
 *           selects from this payload's table at 0x801F3CF8, columns 0 and 2
 *           and rows 1 and 3, and asks the target's record probe 0x801F34F8 for
 *           every cell of that box. A probe answer that is not negative, which
 *           is a live record inside the box, returns 0 at once; only a box whose
 *           every cell answers -1 falls through.
 *           It then returns 0 when the shared flag tester 0x8015B5D4 reports bit
 *           0x1C of the shared flag bank 0x80144F28 set, and otherwise toggles
 *           the matched record's own flag bit at 0x801F3CEF through the shared
 *           toggling helper 0x8015B5F4, queues cue 0x200 through 0x8015DF18,
 *           calls 0x8019ABB0 with 0xF and returns 1.
 *
 *           Shape: the 0x28-byte frame keeps $ra and $s0 to $s3 at
 *           0x20/0x10/0x14/0x18/0x1C and agrees with the declared 0x1A8-byte
 *           boundary. The two arguments are masked where they arrive and stay
 *           in their argument registers through the record scan; the record
 *           scan keeps the key byte in a pointer loaded before the loop; the box
 *           scan is one record type indexed by four times the record index so
 *           the probe call takes one column and one row local untouched, and the
 *           flag bank address is taken once into a pointer local that both flag
 *           calls receive. No jal and no word of this payload names 0x801F3350,
 *           so its caller stays unnamed and both argument roles stay structural.
 *           The key compare is spelled as a zero difference between the table
 *           key byte and the volatile key read, which orders the table load
 *           before the volatile read; the equality spelling measured 104 of 106
 *           instructions with the volatile load one instruction early.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 claimEmptyRecordBox(s32 arg0, s32 arg1) {
  s32 i;
  s32 off;
  s32 col;
  s32 row;
  volatile u8* mode;
  u8* bank;

  i = 0;
  arg0 &= 0xFF;
  arg1 &= 0xFF;
  mode = &recordGameModeTable;
  off = 0;
  for (; i < 3; i++, off += 4) {
    if (arg0 == D_801F3CEC[off] && arg1 == D_801F3CED[off] &&
        D_801F3CEE[off] - *mode == 0) {
      break;
    }
  }
  if (i == 3) {
    return 0;
  }
  for (col = D_801F3CF8[i].firstCol; col < D_801F3CF8[i].lastCol; col++) {
    for (row = D_801F3CF8[i].firstRow; row < D_801F3CF8[i].lastRow; row++) {
      if (queryLiveRecordIndex(col, row) >= 0) {
        return 0;
      }
    }
  }
  bank = &exeFlagBank;
  if (testSharedFlagBit((u32)bank, 0x1C) != 0) {
    return 0;
  }
  func_8015B5F4((u32)bank, D_801F3CEF[i * 4]);
  queueFrontendCue(0x200);
  func_8019ABB0(0xF);
  return 1;
}
