#include "bof3/ui/commu00_internal.h"

/* @source 0x801EEEF0
 * @behavior Services the active-record pool from the requested row index and
 *           the signed weighted tick bound at 0x801455C2: reads the shared
 *           battle counter at 0x8014502C, keeps the remove snapshot at
 *           0x801455B0 within twenty ticks of it, and while the scaled row
 *           index stays below the bound adds records through decrementRandomizedPositionTint
 *           paced by ten elapsed ticks from the 0x801455AC snapshot, stopping
 *           at row twenty and republishing that snapshot; otherwise it keeps
 *           the 0x801455AC snapshot within ten ticks, and while the bound is
 *           zero and the row index is at least two removes records through
 *           removeRandomActiveRecord paced by twenty elapsed ticks from the
 *           0x801455B0 snapshot, stopping at row one and republishing that
 *           snapshot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceActiveRecordPool(u8 row_index) {
  u8* base;
  s32 limit;
  s32 scaled;
  u32 counter;
  s32 count;
  s32 step;
  s32 i;

  base = (u8*)&weightedTickCounter;
  limit = *(s8*)base;
  scaled = row_index * 4;
  if (scaled < limit) {
    counter = *(u32*)(base - 0x596);
    if (counter - recordRemoveSnapshot >= 21) {
      recordRemoveSnapshot = counter - 20;
    }
    if (row_index >= 20) {
      return;
    }
    count = (counter - recordAddSnapshot) / 10;
    step = ((limit - scaled) >> 2) + 1;
    if (step < count) {
      count = step;
    }
    if (count == 0) {
      return;
    }
    for (i = 0; i < count; i++) {
      if (row_index + i == 20) {
        break;
      }
      decrementRandomizedPositionTint();
    }
    recordAddSnapshot = D_8014502C;
  } else if (limit == 0) {
    counter = D_8014502C;
    if (counter - recordAddSnapshot >= 11) {
      recordAddSnapshot = counter - 10;
    }
    if (row_index < 2) {
      return;
    }
    count = (counter - recordRemoveSnapshot) / 20;
    if (count == 0) {
      return;
    }
    for (i = 0; i < count; i++) {
      if (row_index - i == 1) {
        break;
      }
      removeRandomActiveRecord();
    }
    recordRemoveSnapshot = D_8014502C;
  } else {
    counter = D_8014502C;
    if (counter - recordAddSnapshot >= 11) {
      recordAddSnapshot = counter - 10;
    }
    if (counter - recordRemoveSnapshot >= 21) {
      recordRemoveSnapshot = counter - 20;
    }
  }
}
