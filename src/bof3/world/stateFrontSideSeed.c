#include "bof3/bof3.h"

/* Front-side byte of the shared 0x80143F00 game-mode tuple in the main
 * executable, outside this overlay's payload. This span tests the values 2 and
 * 1 as two separate blocks that each re-read the byte. */
extern u8 frontSideRouteState; /* @source 0x80143F03 @kind data */

/* Companion front-side byte of the same tuple, read only in the value-2 arm to
 * choose the mode value 7 or 8 stored into the front-end record byte +3. */
extern u8 D_80143F06; /* @source 0x80143F06 @kind data */

/* Shared main-RAM flag bank of the main executable, outside this overlay's
 * payload, used as the base argument of the shared flag tester and the shared
 * bit clear helper. */
extern u8 exeFlagBank[]; /* @source 0x80144F28 @kind data */

/* Front-end record pointer cell of the main executable, outside this overlay's
 * payload. This span writes its byte +3 and its halfword +0x0A. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* Scratchpad work record pointer cell, shared by all overlays; the reviewed
 * map does not bind this word, so it stays address-anchored. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared flag tester of the main executable: returns nonzero when the bit its
 * second argument selects is set in the bank its first argument addresses. */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* Shared bit clear helper of the same bank. */
extern void clearSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5A8 */

/* @source 0x801F4140
 * @behavior Entry 10 of the 25-entry overlay handler table at 0x801F6830 of
 *           this payload, published by the word at 0x801F6858. Handles the
 *           front-side byte frontSideRouteState values 2 and 1 as two separate blocks
 *           that each re-read the byte. On the value 2 block it tests flag bit
 *           0x4A of the shared flag bank exeFlagBank through testSharedFlagBit;
 *           when set it clears that bit through clearSharedFlagBit, stores 7 into
 *           byte +3 of the front-end record published through workCounterRecordState when
 *           D_80143F06 reads zero and 8 otherwise, then stores 0xFFFE into the
 *           record halfword +0x0A. When bit 0x4A stays clear it tests bit
 *           0x48; a set bit leaves the block to the value-1 test and the
 *           default seed. With bit 0x48 clear it tests bit 0x49 and seeds the
 *           scratchpad work record halfword +0x3E through the pointer cell
 *           0x1F800044 with -0x240 when that bit is set and 0x9C0 when clear,
 *           then raises flag 0x40 of the work record byte +0x00 from a fresh
 *           read. On the value 1 block the 0x4A arm clears the same bit,
 *           stores 7 into the record byte +3 and 0xFFFE into its halfword
 *           +0x0A; when 0x4A is clear a clear bit 0x49 seeds the work record
 *           halfword +0x3E with 0x9C0 and raises flag 0x40 from a fresh byte
 *           read. A set 0x49 bit, and every other front-side value, seeds the
 *           work record halfword +0x3E with 0x3C0 and touches nothing else.
 *           Takes no arguments and returns nothing; the 0x18-byte frame keeps
 *           $ra at +0x14 and $s0 at +0x10, and no jal in this payload reaches
 *           the span, so its argument roles stay structural.
 * @status exact
 * @match 100.00
 * @residual none
 */

void stateFrontSideSeed(
    void) {
  u8* bank;

  if (frontSideRouteState == 2) {
    u8* record;
    u8 mode;
    u8* work;
    u8 flag;
    s16 seed;

    bank = exeFlagBank;
    if (testSharedFlagBit((u32)bank, 0x4A) != 0) {
      clearSharedFlagBit(bank, 0x4A);
      record = workCounterRecordState;
      mode = D_80143F06;
      *(u16*)(record + 0xA) = 0xFFFE;
      if (mode == 0) {
        record[3] = 7;
      } else {
        record[3] = 8;
      }
      return;
    }
    if (testSharedFlagBit((u32)bank, 0x48) == 0) {
      if (testSharedFlagBit((u32)bank, 0x49) == 0) {
        work = D_1F800044;
        seed = 0x9C0;
      } else {
        work = D_1F800044;
        seed = -0x240;
      }
      FIELD_REF(u16, work, 0x3E) = seed;
      work = D_1F800044;
      flag = work[0];
      work[0] = flag | 0x40;
      return;
    }
  }
  if (frontSideRouteState == 1) {
    u8* work;
    u8 flag;
    s16 seed;

    bank = exeFlagBank;
    if (testSharedFlagBit((u32)bank, 0x4A) != 0) {
      clearSharedFlagBit(bank, 0x4A);
      workCounterRecordState[3] = 7;
      *(u16*)(workCounterRecordState + 0xA) = 0xFFFE;
      return;
    }
    if (testSharedFlagBit((u32)bank, 0x49) == 0) {
      work = D_1F800044;
      flag = work[0];
      seed = 0x9C0;
      FIELD_REF(u16, work, 0x3E) = seed;
      work[0] = flag | 0x40;
      return;
    }
  }
  FIELD_REF(u16, D_1F800044, 0x3E) = 0x3C0;
}
