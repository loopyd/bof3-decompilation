#include "bof3/bof3.h"

extern u8 recordTable[];
extern u8 frontEntryHandlerState[];
extern u8 D_80143FD3[];
extern u8 D_80143FFE[];
extern u8 headerCounterState[]; /* @source 0x80144002 */
typedef struct {
  u16 w0;
  u16 w1;
  s16 w2;
} SeedEntry;

extern SeedEntry D_801FDE40[];
extern u16 frontStepCountdownState;

u8 findFreeRecord(void);
void queueFrontendCue(u32 cue);

/* @source 0x801FC094
 * @behavior Seeds the cue records matching the current countdown halfword. It
 * walks twelve 6-byte entries at 0x801FDE40 with an unsigned byte counter and,
 * when the entry's signed halfword at +4 equals the shared countdown halfword
 * frontStepCountdownState, asks findFreeRecord for a free record index; when that index reads
 * 0xFF it returns at once. Otherwise it seeds the 0x74-byte record at
 * 0x80143FC8 plus index * 0x74 with byte 0 = 1, byte 5 = 0x18, byte 0x0B =
 * 0x18, the entry's two unsigned halfwords at +0 and +2 into the record
 * halfwords at +0x36 and +0x3A, and queues cue 0x202 + (i % 3) through
 * queueFrontendCue. It takes no arguments, returns nothing, and its 0x28-byte
 * frame keeps $ra and $s0-$s3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedMatchedCueRecords(void) {
  u32 offset;
  u8 index;
  u8 i;

  i = 0;
  do {
    if (D_801FDE40[i].w2 == frontStepCountdownState) {
      index = findFreeRecord();
      if (index == 0xFF) {
        return;
      }
      offset = (u32)index * 0x74u;
      recordTable[offset + 5] = 0x18;
      recordTable[offset + 0x0B] = 0x18;
      recordTable[offset] = 1;
      *(u16*)(recordTable + offset + 0x36) = D_801FDE40[i].w0;
      *(u16*)(recordTable + offset + 0x3A) = D_801FDE40[i].w1;
      queueFrontendCue(0x202 + ((u32)i % 3));
    }
    i++;
  } while (i < 0xC);
}
