#include "bof3/bof3.h"

/* Shared key byte of the main executable whose low nibble selects a cue table
 * entry. */
extern volatile u8 recordGameModeTable; /* @source 0x80145E98 @kind unknown */

/* Shared main-RAM flag bank the claim tests and arms through the three flag
 * helpers below. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind unknown */

typedef struct ClaimCueRecordRowEntry {
  u8 field_00;
  u8 field_01;
  u8 field_02;
  u8 field_03;
} ClaimCueRecordRowEntry;

/* Local cue table at 0x801F63CC: four 4-byte entries whose flag indices are
 * 0x18, 0x19, 0x1A and 0x1B. */
extern ClaimCueRecordRowEntry D_801F63CC[]; /* @source 0x801F63CC @kind data */

/* Shared 0x74-byte-stride front-end record table this claim seeds. */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind unknown */

/* Shared main-executable flag helpers: 0x8015B5D4 tests a bank bit,
 * 0x8015B5F4 sets it, 0x8015B580 clears it, 0x8015DF18 queues a cue and
 * 0x8019601C allocates the next free front-end record index (0xFF when the
 * table is full). */
u32  testSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5D4 */
void func_8015B5F4(void* flag_bank, u8 bit_index);
void setSharedFlagBit(void* flag_bank, u8 bit_index);
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */
s32  findFreeRecord(void);

/* @source 0x801F4F60
 * @behavior Overlay cue-table claim callback referenced from the main
 *           executable's overlay entry table, taking two byte arguments. It
 *           scans the four 4-byte entries of the local cue table 0x801F63CC
 *           for the first one whose bytes 0 and 1 equal the two arguments and
 *           whose byte 2 masked with 0x0F equals the shared key byte
 *           0x80145E98; if none matches it returns 0. On a match it returns 0
 *           when the shared flag tester testSharedFlagBit reports bank
 *           &exeFlagBank bit 0x1C set, otherwise it arms the matching entry's
 *           own flag bit through func_8015B5F4, queues cue 0x206 through
 *           queueFrontendCue, and asks the allocator findFreeRecord for a
 *           front-end record index. When that answer is not 0xFF it clears
 *           bank bit 0x1C through setSharedFlagBit and seeds the 0x74-byte-stride
 *           record row at 0x80143FC8: byte 0 to 1, byte 1 to 0, byte 5 to
 *           0x18, byte 0x0B to 0x1B, and the entry's bytes 0 and 1 as
 *           halfwords at +0x36 and +0x3A. Both the seeded and the table-full
 *           allocator path return 1. Takes its two arguments masked to bytes,
 *           returns that flag word and keeps the 0x20-byte frame holding $s0
 *           to $s2 and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 claimCueRecordRow(s32 arg0, s32 arg1) {
  s32          i;
  u8           slot;
  u32          row;
  volatile u8* key;

  i = 0;
  arg0 &= 0xFF;
  arg1 &= 0xFF;
  key = &recordGameModeTable;
  for (; i < 4; i++) {
    if (arg0 == D_801F63CC[i].field_00 &&
        arg1 == D_801F63CC[i].field_01 &&
        (D_801F63CC[i].field_02 & 0x0F) == *key) {
      break;
    }
  }
  if (i == 4) {
    return 0;
  }
  if (testSharedFlagBit(&exeFlagBank, 0x1C) != 0) {
    return 0;
  }
  func_8015B5F4(&exeFlagBank, D_801F63CC[i].field_03);
  queueFrontendCue(0x206);
  slot = (u8)findFreeRecord();
  if (slot != 0xFF) {
    setSharedFlagBit(&exeFlagBank, 0x1C);
    row = (u32)slot * 0x74;
    recordTable[row + 5] = 0x18;
    recordTable[row + 0x0B] = 0x1B;
    recordTable[row + 1] = 0;
    recordTable[row] = 1;
    *(u16*)(recordTable + row + 0x36) = D_801F63CC[i].field_00;
    *(u16*)(recordTable + row + 0x3A) = D_801F63CC[i].field_01;
  }
  return 1;
}
