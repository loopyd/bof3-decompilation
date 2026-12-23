#include "bof3/bof3.h"

extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind unknown */
extern u16 D_80143F00; /* @source 0x80143F00 @kind unknown */
extern u16 selectionContextSeedState; /* @source 0x80143F10 @kind unknown */
extern u8 D_80144ED0[]; /* @source 0x80144ED0 @kind unknown */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */
extern u8* publishedWorkRecordState; /* @source 0x80146250 @kind data */
extern u8 D_80146254; /* @source 0x80146254 @kind unknown */
extern u16 D_80146258; /* @source 0x80146258 @kind unknown */
extern u16 D_8014625A; /* @source 0x8014625A @kind unknown */
extern u8 D_801F5C0C[][6]; /* @source 0x801F5C0C @kind table */
extern u8 D_801F5C0D[]; /* @source 0x801F5C0D @kind table */

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
u32 func_8014D8D4(u8 arg0);
extern u8 advanceFrontWorkSequence(void); /* @source 0x8014D978 */
void func_801C2538(void);
void scaleEntityView(void);
void func_801B0DFC(void);
void transitionSharedFlags(void);
u8 queryPositionBounds(u8 index);

/* @source 0x801F2DCC
 * @behavior Per-frame work-record sync for this area. When D_80143BB0 holds 5
 *           and the context seeds D_80143F00 and selectionContextSeedState differ, it only
 *           runs the target-local flag transition
 *           transitionSharedFlags, which clears
 *           bit 2 and sets bit 3 of the shared flag bank 0x80144F28, and
 *           returns. Otherwise it clears bit 0x2000 of the shared world flags
 *           D_80146258, keeps the incoming
 *           scratchpad work cursor 0x1F800044 in a register and walks the
 *           D_80146254 live records of the 0x140-byte array at partyWorkRecordTable.
 *           Each iteration publishes that record as publishedWorkRecordState and as the
 *           scratch cursor, and treats the record as absent when area flag 0x25
 *           of the bank D_80144ED0, area flag 0x3A of the bank 0x20 bytes below
 *           it, or a 0xFF bounds index from 0x801F2D00 says so: an absent
 *           record only loses its bit in the saved cursor bitmask byte 0x0B and
 *           in D_8014625A. Otherwise a record whose bit is clear in both masks
 *           is activated by setting shared work mode publishedWorkRecordState[0x11C] to 2,
 *           clearing countdown byte 9, raising both bits and copying kind byte
 *           D_801F5C0C of its six-byte bounds record into byte 8, with bit 2 of
 *           that kind flipped when the flag bank 0x80144F28 holds the paired
 *           D_801F5C0D byte, before the kind is handed to func_8014D8D4. An
 *           already active record runs the shared step func_801C2538 and, for
 *           index 0 only, scaleEntityView while its countdown reads zero,
 *           otherwise it refreshes byte 8 the same way and, when the kind
 *           changed, mirrors the motion words +0x0C, +0x10 and +0x14 and
 *           reflects the countdown as 8 minus itself. Every active path then
 *           runs func_801B0DFC, steps the countdown down by one, releases the
 *           shared hold through advanceFrontWorkSequence and raises bit 0x2000 of
 *           D_80146258. The saved cursor is restored last, and the trailing
 *           guard clears bit 0x2000 again when D_80143BB0 holds 5. Takes no
 *           arguments and returns nothing.
 * @status partial
 * @match 95.87
 * @residual The flag bank uses s3 instead of s4 and the mask seed uses s4
 *           instead of s3. Only those register operands differ.
 */
void syncFlagsBounds(void) {
  u8* saved;
  u8* bank;
  u8* record;
  u8* cursor;
  s32 i;
  u32 index;
  u8 bounds;
  u8 kind;
  u32 maskSeed;

  if (D_80143BB0 == 5 && D_80143F00 != selectionContextSeedState) {
    transitionSharedFlags();
    return;
  }
  D_80146258 &= 0xDFFF;
  saved = D_1F800044;
  i = 0;
  if (D_80146254 != 0) {
    bank = D_80144ED0;
    maskSeed = 1;
    do {
    index = i & 0xFF;
    record = &partyWorkRecordTable[index * 0x140];
    publishedWorkRecordState = record;
    D_1F800044 = record;
    if (testSharedFlagBit((u32)bank, 0x25) != 0 ||
        testSharedFlagBit((u32)(bank - 0x20), 0x3A) != 0 ||
        (bounds = queryPositionBounds(
             (u8)index)) == 0xFF) {
      if (((saved[0xB] >> index) & 1) != 0) {
        saved[0xB] &= ~(maskSeed << index);
        D_8014625A &= ~(maskSeed << index);
      }
      goto next_record;
    }
    if (((saved[0xB] >> index) & 1) == 0) {
      if ((((D_80146258 | D_8014625A) >> index) & 1) != 0) {
        goto next_record;
      }
      publishedWorkRecordState[0x11C] = 2;
      D_1F800044[9] = 0;
      saved[0xB] |= maskSeed << index;
      D_8014625A |= maskSeed << index;
      D_1F800044[8] = D_801F5C0C[bounds][0];
      if (testSharedFlagBit((u32)(bank + 0x58), D_801F5C0D[bounds * 6]) != 0) {
        D_1F800044[8] ^= 4;
      }
      func_8014D8D4(D_1F800044[8]);
      goto next_record;
    }
    if (D_1F800044[9] == 0) {
      func_801C2538();
      if (index == 0) {
        scaleEntityView();
      }
    } else {
      kind = D_801F5C0C[bounds][0];
      if (testSharedFlagBit((u32)(bank + 0x58), D_801F5C0D[bounds * 6]) != 0) {
        kind ^= 4;
      }
      if (D_1F800044[8] != kind) {
        D_1F800044[8] = kind;
        cursor = D_1F800044;
        *(s32*)(cursor + 0xC) = -*(s32*)(cursor + 0xC);
        *(s32*)(cursor + 0x10) = -*(s32*)(cursor + 0x10);
        *(s32*)(cursor + 0x14) = -*(s32*)(cursor + 0x14);
        cursor[9] = 8 - cursor[9];
      }
    }
    func_801B0DFC();
    D_1F800044[9]--;
    advanceFrontWorkSequence();
    D_80146258 |= 0x2000;
  next_record:
    i++;
    } while ((u32)(i & 0xFF) < D_80146254);
  }
  if (D_80143BB0 == 5) {
    D_80146258 &= 0xDFFF;
  }
  D_1F800044 = saved;
}
