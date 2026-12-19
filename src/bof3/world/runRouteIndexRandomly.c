#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DE82C
 * @behavior AREA030 work-record handler 1 of the 0x801E2314 table. While the record step
 * countdown byte 0x09 is non-zero it only integrates that step through
 * stateTripleWhileActive and runs
 * advanceFrontWorkSequence, and the same pair closes every other path except the entry
 * request below. Otherwise it first consults the shared entry gate
 * checkEntrySelect and, when that reports
 * a match, sets the work-record handler byte 0x01 to 3 and leaves through that
 * pair. With the gate clear it rolls rand() once and reuses the single roll.
 * While the entry latch D_801E3200 is clear, the record signed counter 0x3E is
 * zero, the roll low two bits are clear, the phase byte workRecordTypeTable is not 4
 * and record byte 0x06 is not 0x16, it arms the latch, loads the entry
 * halfword 0x12 of the areaScaleRecordTable scale record selected by record byte 0x06
 * through applyMainLookupRecord, queues cue 0x206 unless record flag 0x80 is
 * set, clears record flag bit 5 and record bytes 0x2A/0x48, selects
 * active-work sequence 0 through selectActiveWorkSequence(0), advances handler
 * byte 0x01 and returns without the integration pair. Otherwise it steps the
 * route index byte 0x08 to the neighbouring route by one modulo 8 (down when
 * roll bit 8 is clear, up when it is set) whenever roll bit 4 is set,
 * re-derives the step words through
 * deriveReflectStepsReindex, mirrors the
 * step-mode row trailing byte into record byte 0x2A and selects that row
 * leading byte through func_8014D8D4. It then sets the countdown step word
 * 0x14 from the sampled map height of the record x at 0x34 and y at 0x38
 * advanced by the step words 0x0C/0x10 shifted 4: the sampled height less the
 * counter divided by 16 while the counter sits below that sampled height, else
 * zero, and then, while roll bit 0x10 is set, 2 when roll bit 0x20 is also set
 * and the counter plus 0x20 has reached the negated scale byte 0x1A times 256,
 * or -2 when roll bit 0x20 is clear and the counter less 0x20 holds at or
 * above both the sampled height and the negated scale byte plus one times 256.
 * Roll bit 0x40 clears the step words 0x0C, 0x10 and 0x14, and the countdown
 * byte 0x09 restarts at 0x10 before the integrating pair. The scratchpad
 * cursor at 0x1F800044 is reloaded for every group of record accesses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runRouteIndexRandomly(
    void) {
  u8* timer;
  u8* gateWork;
  u8* flags;
  u8* marker;
  u8* entryMarker;
  u8* entry;
  u8* phase;
  u8* route;
  u8* row;
  u8* point;
  u8* rateWork;
  u8* clearWork;
  s16 distance;
  s16 counter;
  u8 roll;

  timer = scratchpadWorkPointer;
  if (timer[9] == 0) {
    if (checkEntrySelect()) {
      u8 nextHandler;
      do {
        nextHandler = 3;
      } while (0);
      phase = scratchpadWorkPointer;
      phase[1] = nextHandler;
    } else {
      u32 initialRoll;
      initialRoll = rand();
      roll = initialRoll;
      if (D_801E3200 == 0) {
        gateWork = scratchpadWorkPointer;
        if (*(s16*)(gateWork + 0x3E) == 0 && (initialRoll & 3) == 0 &&
            workRecordTypeTable != 4 && gateWork[6] != 0x16) {
          D_801E3200 = 1;
          applyMainLookupRecord(areaScaleRecordTable[gateWork[6]].entry_12);
          if ((scratchpadWorkPointer[0] & 0x80) == 0) {
            queueFrontendCue(0x206);
          }
          flags = scratchpadWorkPointer;
          flags[0] = (u8)(flags[0] & 0xDF);
          entryMarker = scratchpadWorkPointer;
          entryMarker[0x2A] = 0;
          entry = scratchpadWorkPointer;
          entry[0x48] = 0;
          selectActiveWorkSequence(0);
          phase = scratchpadWorkPointer;
          phase[1] = (u8)(phase[1] + 1u);
          return;
        }
      }
      if (roll & 4) {
        if (roll & 8) {
          route = scratchpadWorkPointer;
          route[8] = (u8)((route[8] + 1u) & 7u);
        } else {
          route = scratchpadWorkPointer;
          route[8] = (u8)((route[8] - 1u) & 7u);
        }
      }
      deriveReflectStepsReindex();
      marker = scratchpadWorkPointer;
      marker[0x2A] = D_801E2330[marker[8]].byte_01;
      row = scratchpadWorkPointer;
      func_8014D8D4(D_801E2330[row[8]].request_00);
      point = scratchpadWorkPointer;
      distance = sampleMapHeight(
          *(s32*)(point + 0x34) + (*(s32*)(point + 0x0C) << 4),
          *(s32*)(point + 0x38) + (*(s32*)(point + 0x10) << 4));
      rateWork = scratchpadWorkPointer;
      counter = *(s16*)(rateWork + 0x3E);
      if (counter < distance) {
        *(s32*)(rateWork + 0x14) = (distance - counter) / 16;
      } else {
        *(s32*)(rateWork + 0x14) = 0;
        if (roll & 0x10) {
          if (roll & 0x20) {
            counter = *(s16*)(rateWork + 0x3E);
            if (counter != 0 &&
                -(((s32)areaScaleRecordTable[rateWork[6]].unk_1A) << 8) >=
                    counter + 0x20) {
              *(s32*)(rateWork + 0x14) = 2;
            }
          } else {
            counter = *(s16*)(rateWork + 0x3E);
            if (counter - 0x20 >= distance &&
                counter - 0x20 >=
                    -((((s32)areaScaleRecordTable[rateWork[6]].unk_1A) + 1) << 8)) {
              *(s32*)(rateWork + 0x14) = -2;
            }
          }
        }
      }
      if (roll & 0x40) {
        clearWork = scratchpadWorkPointer;
        *(s32*)(clearWork + 0x0C) = 0;
        *(s32*)(clearWork + 0x10) = 0;
        *(s32*)(clearWork + 0x14) = 0;
      }
      scratchpadWorkPointer[9] = 0x10;
    }
  }
  stateTripleWhileActive();
  advanceFrontWorkSequence();
}
