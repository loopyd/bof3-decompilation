#include "bof3/bof3.h"
#include <rand.h>

extern s16 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C @kind function */

typedef struct SignedPairEntry {
  s8 x;
  s8 y;
} SignedPairEntry;

extern SignedPairEntry signedPositionPairs[]; /* @source 0x801D27B0 @kind data */

typedef struct SignedPairRecord {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  s32 unk_04;
  s32 unk_08;
  s32 unk_0c;
  s32 unk_10;
} SignedPairRecord;

/* @source 0x801D19A0
 * @behavior Overlay init helper called by seedWorkPositionTimer at
 * 0x801D0C84: it walks eight 0x14-byte records at 0x800E6000 with an
 * unsigned 16-bit counter and for each record stores 1 into its lead byte,
 * clears byte 1, seeds bytes 2 and 3 from rand() OR 0xF0 and rand() AND
 * 0x1F, expands the signed coordinate pair from the 0x801D27B0 table into
 * words 4 and 8 shifted left 16, and stores the shared distance helper's
 * answer for those words shifted left 16 into word 0x0C. It takes no
 * arguments and returns nothing; its 0x30-byte frame saves $ra and $s0-$s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeSignedPairRecords(void) {
  u8* flags;
  SignedPairRecord* record;
  u16 i;
  u8 frame_reserve[0x10];

  flags = PSX_PTR(u8, 0x800E6000u);
  i = 0;
  record = PSX_PTR(SignedPairRecord, 0x800E6000u);
  do {
    *flags = 1;
    record->unk_01 = 0;
    record->unk_02 = rand() | 0xF0;
    record->unk_03 = rand() & 0x1F;
    record->unk_04 = signedPositionPairs[i].x << 16;
    record->unk_08 = signedPositionPairs[i].y << 16;
    record->unk_0c = sampleMapHeight(record->unk_04, record->unk_08) << 16;
    flags += 0x14;
    i++;
    record++;
  } while (i < 8u);
}
