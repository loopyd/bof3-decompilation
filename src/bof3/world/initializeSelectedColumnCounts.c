#include "bof3/world/area03004_internal.h"

extern u8 selectionContextKindState; /* @source 0x80143F1C @kind unknown */
extern u8 workCountsSelectorColumn[]; /* @source 0x801E2DF4 @kind table */

/*
 * @source 0x801DE1C0
 * @behavior Walks 23 count-table columns selected by selectionContextKindState,
 * initializes consecutive work records, seeds their halfword 0x90
 * amounts from rand(), derives halfwords 0x8C/0x8E, optionally
 * increments the seeded amount, and clears work bytes 1-4 and 0x5C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeSelectedColumnCounts(void) {
  s32 column;
  s32 recordIndex;
  s32 remaining;
  s32 attempts;
  s32 retryCount;
  s32 i;
  s32 scaled;
  u32 amountLimit;
  u32 half;
  u32 scaleOffset;
  u32 slot;
  u16 amount;
  s32 pendingAmount;
  s32 sampledAmount;
  u8* record;
  u8* amountRecord;
  u8* seedWork;
  u8* amountWork;
  u8* scaleWork;
  u8* clearWork;
  Area030WorkRecord* range;
  Area030WorkRecord* retryRange;

  column = 0;
  recordIndex = 0;
  for (; column < 0x17; column++) {
    amountWork = workCountsSelectorColumn;
    pendingAmount = selectionContextKindState;
    amountLimit = pendingAmount << 1;
    amountLimit += pendingAmount;
    amountLimit <<= 3;
    amountLimit -= pendingAmount;
    amountLimit = (u32)(amountWork + amountLimit);
    amountLimit += column;
    remaining = *(u8*)amountLimit;
    if (remaining > 0) {
      do {
        record = (u8*)&workRecordTable[recordIndex];
        scratchpadWorkPointer = record;
        workRecordCursorState = (Area030WorkRecord*)record;
        record[0] = 0x21;

        seedWork = scratchpadWorkPointer;
        seedWork[5] = (u8)recordIndex;
        seedWork = scratchpadWorkPointer;
        seedWork[6] = (u8)column;

        pendingAmount = rand() & 0xFF;
        amountLimit = (u32)workRecordCursorState;
        amountWork = scratchpadWorkPointer;
        *(u16*)(amountLimit + 0x90u) = pendingAmount;
        amountRecord = (u8*)amountLimit;
        for (;;) {
          pendingAmount = amountWork[6];
          amountLimit = pendingAmount << 3;
          amountLimit += pendingAmount;
          amountLimit <<= 2;
          amountLimit = *((u8*)areaScaleRecordTable + amountLimit + 0x1Fu);
          sampledAmount = *(u16*)(amountRecord + 0x90u);
          if (amountLimit < (u16)sampledAmount) {
            pendingAmount = amountLimit >> 1;
            pendingAmount = sampledAmount - pendingAmount;
            *(u16*)(amountRecord + 0x90u) = pendingAmount;
            continue;
          }
          half = amountLimit >> 1;
          amountLimit = sampledAmount;
          if ((u16)sampledAmount < half) {
            amountLimit = half;
          }
          *(u16*)(amountRecord + 0x90u) = amountLimit;
          break;
        }

        range = workRecordCursorState;
        scaleWork = scratchpadWorkPointer;
        scaleOffset = scaleWork[6] * sizeof(Area030ScaleRecord);
        amount = *(u16*)((u8*)range + 0x90u);
        scaled = (s32)*((u8*)areaScaleRecordTable + scaleOffset + 0x1Eu) *
                 (((s32)amount * 10) /
                  (s32)*((u8*)areaScaleRecordTable + scaleOffset + 0x1Fu));
        scaled /= 10;
        range->limit_8C = (s16)scaled;
        range->value_8E = (s16)scaled;

        slot = scaleWork[6];
        if (slot != 0x15u) {
          amountLimit = areaScaleRecordTable[slot].limit;
          if (*(u16*)((u8*)range + 0x90u) == amountLimit) {
            retryCount = (u8)(amountLimit / 10u);
            i = 0;
            if (i <= retryCount) {
              attempts = retryCount;
              do {
                if ((rand() & 1) == 0) {
                  break;
                }
                retryRange = workRecordCursorState;
                *(u16*)((u8*)retryRange + 0x90u) += 1;
                i++;
              } while (i <= attempts);
            }
          }
        }

        clearWork = scratchpadWorkPointer;
        clearWork[1] = 0;
        clearWork = scratchpadWorkPointer;
        clearWork[2] = 0;
        clearWork = scratchpadWorkPointer;
        clearWork[3] = 0;
        clearWork = scratchpadWorkPointer;
        clearWork[4] = 0;
        clearWork = scratchpadWorkPointer;
        clearWork[0x5C] = 0;

        recordIndex++;
        remaining--;
      } while (remaining > 0);
    }
  }
}
