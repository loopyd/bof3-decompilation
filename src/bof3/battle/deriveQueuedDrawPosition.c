#include "bof3/battle/battle03_internal.h"

/* @source 0x801E8DD8
 * @behavior Derives the rendering position of the queued work record published
 * at 0x801EB4E0 into the scratch work halfwords: for the first three records the
 * x delta is the signed byte at panelXOffsets indexed by record byte +0x08 * 2 plus
 * the +0x79 byte of the 0x140-stride local work record * 8, the y delta is
 * partyLowDeltaTable[byte79 * 2] while record byte +0x08 is below two and
 * partyHighDeltaTable[byte79 * 2] otherwise, and record halfwords +0x2E/+0x30 become
 * scratch +0x2E/+0x30 with those deltas applied (+0x30 also minus 8) while +0x32
 * is copied across. Enemy records take the x delta from the signed byte at
 * enemyXDeltaTable and the y delta from the class table enemyClassBiasTable row selected by the
 * enemyClassIdTable class byte of the same 0x118-stride record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void deriveQueuedDrawPosition(void) {
  Battle03LocalWork* work;
  s8                 dx;
  u8                 dy;
  u16*               scratch;
  s32                enemy;
  s32                slot;

  work = (Battle03LocalWork*)(void*)battleCurrentLocalWork;
  if (work->unk_05 < 3u) {
    dx = *(s8*)&panelXOffsets[partyWorkRecordTable[work->unk_05].unk_79 * 8 +
                           work->unk_08 * 2];
    scratch = (u16*)(void*)D_1F800044;
    *(u16*)((u8*)scratch + 0x2e) = *(u16*)((u8*)work + 0x2e) + dx;
    if (work->unk_08 < 2u) {
      slot = work->unk_05;
      dy = partyLowDeltaTable[partyWorkRecordTable[slot].unk_79 * 2];
    } else {
      slot = work->unk_05;
      dy = partyHighDeltaTable[partyWorkRecordTable[slot].unk_79 * 2];
    }
    *(u16*)((u8*)scratch + 0x30) = *(u16*)((u8*)work + 0x30) - dy - 8u;
    *(u16*)((u8*)D_1F800044 + 0x32) = *(u16*)((u8*)battleCurrentLocalWork + 0x32);

  } else {
    enemy = (s32)work->unk_05 - 3;
    dx = *(s8*)&enemyXDeltaTable[enemy * 0x118];
    *(u16*)((u8*)D_1F800044 + 0x2e) = *(u16*)((u8*)work + 0x2e) + dx;
    slot = work->unk_05;
    enemy = slot - 3;
    dy = PSX_REF(u8, 0x800E40CBu + enemyClassIdTable[enemy * 0x118] * 0x88);
    *(u16*)((u8*)D_1F800044 + 0x30) = *(u16*)((u8*)work + 0x30) - dy - 8u;
    *(u16*)((u8*)D_1F800044 + 0x32) = *(u16*)((u8*)work + 0x32);
  }
}
