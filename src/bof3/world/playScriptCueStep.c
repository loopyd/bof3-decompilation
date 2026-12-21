#include "bof3/bof3.h"

extern u16 D_80143F00; /* @source 0x80143F00 @kind unknown */
extern void* selectedRecordPointerTable[]; /* @source 0x8017F974 @kind table */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind unknown */
extern s16 D_801F5388[]; /* @source 0x801F5388 @kind table */

void startFrontendAction(s32 arg0); /* @source 0x80150224 */

/* @source 0x801F439C
 * @behavior Overlay handler reached only from the code-pointer word at
 * 0x801F5314 in this target payload handler run at 0x801F52F0; no jal in the
 * payload names it. It indexes the shared world record table selectedRecordPointerTable with
 * the shared route halfword D_80143F00, takes the record word at offset 0x10 as
 * a table of per-state byte-script pointers, picks the entry with byte +0x03
 * of the front record published through the pointer cell at 0x80148210, adds
 * that record halfword +0x0A as the byte offset and reads the command byte at
 * offset +0x02. It passes the signed halfword at that byte index of the payload
 * table D_801F5388 to the shared cue helper startFrontendAction, stores 2 into the
 * shared phase byte D_80143BB0, clears bit 0x10 and sets bit 0x20 of the front
 * record byte 0 through fresh pointer reads, and advances the front record
 * halfword +0x0A by one. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void playScriptCueStep(void) {
  u32* states;
  u8* work;
  u8* script;
  u8* cursor;
  u16 offset;

  work = workCounterRecordState;
  states = *(u32**)((u8*)selectedRecordPointerTable[D_80143F00] + 0x10);
  script = (u8*)states[work[3]];
  offset = *(u16*)(work + 0xA);
  cursor = script + offset;
  startFrontendAction(D_801F5388[cursor[2]]);
  D_80143BB0 = 2;
  workCounterRecordState[0] &= 0xEF;
  workCounterRecordState[0] |= 0x20;
  *(u16*)(workCounterRecordState + 0xA) += 1;
}
