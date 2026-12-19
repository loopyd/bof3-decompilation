#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801D2648
 * @behavior AREA030 work-record step handler, entry 4 of the local work-record step
 * table 0x801E1D20 dispatched through scratch byte 1: while the record timer
 * byte 0x0A is nonzero it counts that byte down and, once it reaches zero on
 * the same pass, reloads it from byte 0x10 of the shared limit record
 * limitRecordPointerState when that record's signed byte 0x0F sits below the record byte
 * 0x07, which it then steps back by one. It then integrates the step words
 * 0x0C/0x10 into the record positions 0x34/0x38, adds the accumulator pair
 * 0x14/0x20 and accumulates that sum into verticalStep 0x3C; while that total
 * stays positive with an empty 0x20 accumulator it either restarts the climb
 * (0x14 = 0x40000, 0x20 = -0x8000) and arms the shared 0x80143FC8 entry record
 * picked by findFreeRecord with flags 1 and byte 0x05 10 when the record flag
 * byte 0x0B is set, or clears the 0x3C total otherwise. On the exhausted path
 * it drops the 0x20 accumulator once the total has gone negative and publishes
 * whether the total is still positive into record byte 0x0B. It then clears
 * record byte 0x5C, gates bit 5 of record byte 0 from the signed counter 0x3E
 * (clearing byte 0x5D on the live counter), mirrors byte 0x5D into 0x5E and
 * 0x5F, requests the frontend state selected by the sign of verticalStep 0x10
 * (2 when positive, 3 at zero, 0 when negative) through func_8014D8D4, runs
 * advanceFrontWorkSequence, stores 2 in record byte 0x48 and finishes with the per-record
 * scroll updater stateComputeScrollStep.
 * @status exact
 * @match 100.00
 * @residual none
 */
void integrateMotionConditionallyScroll(void) {
  u8* work;
  u8* timer;
  u8* entry;
  u8* limit;
  u8* rec;
  u8* state;
  u8* flags;
  u8* level;
  u8* reset;
  u8* mirrorA;
  u8* mirrorB;
  u8* motion;
  u8* tail;
  s32 total;
  s32 verticalStep;
  u8 entrySlot;

  work = (u8*)scratchpadWorkPointer;
  if (work[0x0Au] != 0u) {
    work[0x0Au] = (u8)(work[0x0Au] - 1u);
    timer = (u8*)scratchpadWorkPointer;
    if (timer[0x0Au] == 0u) {
      limit = limitRecordPointerState;
      if (((s8*)limit)[0x0Fu] < timer[7u]) {
        timer[0x0Au] = limit[0x10u];
        entry = (u8*)scratchpadWorkPointer;
        entry[7u] = (u8)(entry[7u] - 1u);
      }
    }
  }

  rec = (u8*)scratchpadWorkPointer;
  *(s32*)(rec + 0x34u) = *(s32*)(rec + 0x34u) + *(s32*)(rec + 0x0Cu);
  *(s32*)(rec + 0x38u) = *(s32*)(rec + 0x38u) + *(s32*)(rec + 0x10u);
  total = *(s32*)(rec + 0x3Cu) +
          (*(s32*)(rec + 0x14u) = *(s32*)(rec + 0x14u) + *(s32*)(rec + 0x20u));
  *(s32*)(rec + 0x3Cu) = total;
  if ((total > 0) && (*(s32*)(rec + 0x20u) == 0)) {
    if (rec[0x0Bu] == 0u) {
      *(s32*)(rec + 0x3Cu) = 0;
    } else {
      *(s32*)(rec + 0x14u) = 0x40000;
      *(s32*)(rec + 0x20u) = -0x8000;
      entrySlot = (u8)findFreeRecord();
      if (entrySlot != 0xFFu) {
        recordTable[entrySlot].flags_00 = 1u;
        recordTable[entrySlot].byte_05 = 10u;
      }
    }
  } else {
    state = (u8*)scratchpadWorkPointer;
    if ((*(s32*)(state + 0x3Cu) < 0) && (*(s32*)(state + 0x20u) != 0)) {
      *(s32*)(state + 0x20u) = 0;
      state[0x0Bu] = 0u;
    } else if (*(s32*)(state + 0x3Cu) > 0) {
      state[0x0Bu] = 1u;
    } else {
      state[0x0Bu] = 0u;
    }
  }

  flags = (u8*)scratchpadWorkPointer;
  flags[0x5Cu] = 0u;
  level = (u8*)scratchpadWorkPointer;
  if (*(s16*)(level + 0x3Eu) > 0) {
    level[0u] = (u8)(level[0u] & 0xDFu);
    reset = (u8*)scratchpadWorkPointer;
    reset[0x5Du] = 0u;
  } else {
    level[0u] = (u8)(level[0u] | 0x20u);
  }
  mirrorA = (u8*)scratchpadWorkPointer;
  mirrorA[0x5Eu] = mirrorA[0x5Du];
  mirrorB = (u8*)scratchpadWorkPointer;
  mirrorB[0x5Fu] = mirrorB[0x5Du];
  motion = (u8*)scratchpadWorkPointer;
  verticalStep = *(s32*)(motion + 0x10u);
  if (verticalStep > 0) {
    func_8014D8D4(2);
  } else if (verticalStep < 0) {
    func_8014D8D4(0);
  } else {
    func_8014D8D4(3);
  }
  advanceFrontWorkSequence();
  tail = (u8*)scratchpadWorkPointer;
  tail[0x48u] = 2u;
  stateComputeScrollStep();
}
