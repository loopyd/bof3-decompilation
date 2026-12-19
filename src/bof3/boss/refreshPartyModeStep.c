#include "bof3/bof3.h"

/* Shared battle flag byte whose bit 0x2 gates this overlay state switch. */
extern u8 battleStateFlags; /* @source 0x80146328 @kind unknown */

/* Shared battle step byte the state switch stamps with 0x1A immediately before
 * seeding mode tuple 510 on the bit-set path. */
extern u8 D_80146875; /* @source 0x80146875 @kind unknown */

/* Base of the 0x140-stride local work records the battle code keeps for the
 * three party battlers. Byte +0x00 holds the record activity bit 0x1, byte
 * +0x05 the battler index clearBattlerActionFlags takes, byte +0x08 the region
 * selector this hook adds to, and halfword +0x80 the party flags whose bit
 * 0x4000 picks the alternate region base of the record. The original addresses
 * every field through the array symbol rather than through the record pointer,
 * so the fields keep the array spelling here. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */

/* Scratchpad work-record pointer cell: the battle code publishes the record it
 * is working on here. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared battler service of the main executable, lifted at 0x801DD14C as
 * clearBattlerActionFlags: it clears the action scratch flags of the battler
 * whose index it is given and drops that battler from the ranked owner list. */
void clearBattlerActionFlags(u8 arg0); /* @source 0x801DD14C */

/* Shared main-executable region helper, the same family as 0x8014D664 which
 * another overlay documents as taking a work-record byte, the fixed 0x800F0800
 * source base and a size. Its argument roles beyond the first selector byte are
 * unknown, so the address-anchored name and the u8/u32/s32 prototype stay. */
void func_8014D5F0(u8 arg0, u32 arg1, s32 arg2); /* @source 0x8014D5F0 */

/* Shared mode-tuple services of the main executable: 0x801DDED8 seeds the
 * three-byte battle mode tuple with 5, 1 and 0 and 0x801DDF00 seeds it with 5,
 * 2 and 0, the pairing the boss overlays of this archive family record as
 * initModeTuple510 and initModeTuple520. */
void initModeTuple510(void); /* @source 0x801DDED8 */
void initModeTuple520(void); /* @source 0x801DDF00 */

/* @source 0x800C1B4C
 * @behavior Battle-flag state switch of this overlay, published by
 *           publishBattleHooks26 into the shared hook slot 0x801463A4. It reads
 *           the shared battle flag byte 0x80146328 and tests bit 0x2; while that
 *           bit is set it walks the three 0x140-stride local work records that
 *           start at 0x80145E90, one block per party battler, each block the
 *           same four steps in the same order: take the record address into a
 *           pointer register and test the record activity bit 0x1 through it;
 *           when that bit is set, clear the battler action flags through
 *           clearBattlerActionFlags with the record byte +0x05 index, read the
 *           party-flag halfword at +0x80, publish the record address into the
 *           scratchpad work cell 0x1F800044, and call func_8014D5F0 with
 *           0x800F0800 and 0x1800, selecting the record byte +0x08 with 0x1C
 *           added when bit 0x4000 of that halfword is set and with 0x04 added
 *           when it is clear. The halfword load precedes the scratchpad store
 *           and the store precedes the 0x4000 test in source order, so the
 *           published record is visible before the flag decides the region.
 *           After the third block it stores 0x1A into the shared step byte
 *           0x80146875 and runs initModeTuple510 at 0x801DDED8. With bit 0x2
 *           clear it runs initModeTuple520 at 0x801DDF00 instead and refreshes
 *           nothing. The body takes no arguments, keeps the family 0x18-byte
 *           frame with the return address at 0x14 and saved register at 0x10,
 *           and returns nothing; the frame's saved-register spill fills the
 *           delay slot of the flag-bit-two branch because both paths restore it.
 *           Its three record blocks are the same instructions as the sibling
 *           state switch of the boss055/16 overlay, whose tail instead stamps
 *           0x0F into 0x80146875, runs initModeTuple530 and stores 0xFF into
 *           0x80145029, so that sibling supplied the statement order while this
 *           body keeps its own stored value and mode-tuple service. No word of
 *           this payload holds this address and no jal reaches it; the installer
 *           publishBattleHooks26 stores it through the shared hook slot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void refreshPartyModeStep(
    void) {
  u8 *rec;
  u16 flag;

  if ((battleStateFlags & 0x2) != 0) {
    rec = &partyWorkRecordTable[0x0];
    if ((rec[0] & 0x1) != 0) {
      clearBattlerActionFlags(partyWorkRecordTable[0x5]);
      flag = FIELD_REF(u16, partyWorkRecordTable, 0x80);
      D_1F800044 = rec;
      if ((flag & 0x4000) != 0) {
        func_8014D5F0(partyWorkRecordTable[0x8] + 0x1C, 0x800F0800u, 0x1800);
      } else {
        func_8014D5F0(partyWorkRecordTable[0x8] + 0x4, 0x800F0800u, 0x1800);
      }
    }
    rec = &partyWorkRecordTable[0x140];
    if ((rec[0] & 0x1) != 0) {
      clearBattlerActionFlags(partyWorkRecordTable[0x145]);
      flag = FIELD_REF(u16, partyWorkRecordTable, 0x1C0);
      D_1F800044 = rec;
      if ((flag & 0x4000) != 0) {
        func_8014D5F0(partyWorkRecordTable[0x148] + 0x1C, 0x800F0800u, 0x1800);
      } else {
        func_8014D5F0(partyWorkRecordTable[0x148] + 0x4, 0x800F0800u, 0x1800);
      }
    }
    rec = &partyWorkRecordTable[0x280];
    if ((rec[0] & 0x1) != 0) {
      clearBattlerActionFlags(partyWorkRecordTable[0x285]);
      flag = FIELD_REF(u16, partyWorkRecordTable, 0x300);
      D_1F800044 = rec;
      if ((flag & 0x4000) != 0) {
        func_8014D5F0(partyWorkRecordTable[0x288] + 0x1C, 0x800F0800u, 0x1800);
      } else {
        func_8014D5F0(partyWorkRecordTable[0x288] + 0x4, 0x800F0800u, 0x1800);
      }
    }
    D_80146875 = 0x1A;
    initModeTuple510();
  } else {
    initModeTuple520();
  }
}
