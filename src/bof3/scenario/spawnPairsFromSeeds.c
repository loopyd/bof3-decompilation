#include "bof3/bof3.h"
#include <rand.h>

extern u8* findFreeWorkRecord(void); /* @source 0x801D171C @kind function */

typedef struct SeedSpawnRecord {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  s32 unk_04;
  s32 unk_08;
  s32 unk_0c;
  s32 unk_10;
  s32 unk_14;
} SeedSpawnRecord;

typedef struct SeedCountdownRecord {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  s32 unk_04;
  s32 unk_08;
  s32 unk_0c;
  s32 unk_10;
} SeedCountdownRecord;

/* @source 0x801D1A60
 * @behavior Per-frame record spawn pass called by advanceOrCallPair at
 * 0x801D0CF8. It scans eight 0x14-byte seed records at 0x800E6000 with an
 * unsigned 16-bit counter. For each active seed it marks the pass active and
 * decrements the seed byte at +0x03; when that countdown reaches zero it
 * attempts two allocations through findFreeWorkRecord at 0x801D171C, and for
 * each returned record sets its lead byte to 1, byte 2 to (rand() & 0x1F) +
 * 0x20, words +0x04 and +0x08 to the seed coordinates at +0x04 and +0x08
 * plus a random byte shifted left 8 minus 0x10000, word +0x0C to the seed
 * word at +0x0C, word +0x14 to zero and byte +0x03 to rand() & 1. It then
 * reloads the seed byte at +0x03 with rand() & 7. It returns non-zero if any
 * seed was active and zero otherwise; its 0x30-byte frame saves $ra and
 * $s0-$s6.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 spawnPairsFromSeeds(void) {
  s32 active;
  u8* flags;
  u16 i;
  SeedCountdownRecord* seed;
  u16 j;
  SeedSpawnRecord* record;

  active = 0;
  flags = PSX_PTR(u8, 0x800E6000u);
  i = 0;
  seed = PSX_PTR(SeedCountdownRecord, 0x800E6000u);
  do {
    if (*flags != 0) {
      active = 1;
      if ((seed->unk_03)-- == 0) {
        j = 0;
        do {
          record = (SeedSpawnRecord*)findFreeWorkRecord();
          if (record != 0) {
            record->unk_00 = 1;
            record->unk_02 = (rand() & 0x1F) + 0x20;
            record->unk_04 = seed->unk_04 +
                             ((rand() & 0xFF) << 8) - 0x10000;
            record->unk_08 = seed->unk_08 +
                             ((rand() & 0xFF) << 8) - 0x10000;
            record->unk_0c = seed->unk_0c;
            record->unk_14 = 0;
            record->unk_03 = rand() & 1;
          }
          j++;
        } while (j < 2);
        seed->unk_03 = rand() & 7;
      }
    }
    seed++;
    i++;
    flags += 0x14;
  } while (i < 8u);
  return active;
}
