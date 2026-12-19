#include "bof3/bof3.h"

/* Local view of the overlay work record published through the scratchpad
 * pointer cell at 0x1F800044. Only the fields this handler touches are named;
 * the filler fields keep the original offsets. */
typedef struct WorkMotionView {
  u8 unk_00[4];
  u8 unk_04;
  u8 unk_05[4];
  u8 unk_09;
  u8 unk_0a;
  u8 unk_0b;
  s32 unk_0c;
  s32 unk_10;
  s32 unk_14;
} WorkMotionView;

/* Shared main-executable page byte the record phase divider reads; the
 * original loads it unsigned and divides 16 by that byte. */
extern u8 D_80181BD7; /* @source 0x80181BD7 @kind data */

/* Scratchpad pointer cell publishing the overlay work record. The original
 * re-reads the pointer at every access group: three times for the initial
 * byte stores, once for the motion-word group, and again before each of the
 * two tail stores. Other overlay handlers republish this shared cell, so the
 * cell is qualified volatile to keep those per-access reads. */
extern u8* volatile D_1F800044; /* @source 0x1F800044 @kind data */

/* Global pointer cell of the shared record whose halfword at +0x122 this
 * handler lowers by two. */
extern u8* publishedWorkRecordState; /* @source 0x80146250 @kind unknown */

/* @source 0x801F2E9C
 * @behavior Entry 0 of the work-byte-4 handler table at 0x801F49A0 that the
 * dispatcher at 0x801F2E58 reaches; entry 1 of that table is 0x801F2FD4, which
 * continues the phase this body arms. It reads the shared page byte D_80181BD7
 * unsigned and computes the quotient 16 / page, stores 0 in the work-record
 * byte at +0x09, 3 in the byte at +0x0B and that quotient in the phase byte at
 * +0x0A, then loads the record view at the scratchpad pointer cell 0x1F800044
 * once. From the phase byte it computes the two scaled speeds
 * 0x20000 / (phase * 4) and -0x18000 / (phase * 4), stores 0x4200 in the record
 * word at +0x14, the negative speed in the word at +0x10 and the positive
 * speed in the word at +0x0C, then stores 0x0E in the phase byte at +0x0A and 1
 * in the handler byte at +0x04 so the next dispatch reaches entry 1 of the same
 * table. Finally it loads the shared record through pointer cell 0x80146250 and
 * lowers its unsigned halfword at +0x122 by 2. Takes no arguments, builds no
 * frame and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armWorkMotionPhase(void) {
  WorkMotionView* work;
  u8* shared;
  s32 phase;

  phase = 16 / D_80181BD7;
  ((WorkMotionView*)D_1F800044)->unk_09 = 0;
  ((WorkMotionView*)D_1F800044)->unk_0b = 3;
  ((WorkMotionView*)D_1F800044)->unk_0a = phase;
  work = (WorkMotionView*)D_1F800044;
  work->unk_14 = 0x4200;
  work->unk_0c = 0x20000 / (work->unk_0a * 4);
  work->unk_10 = -0x18000 / (work->unk_0a * 4);
  ((WorkMotionView*)D_1F800044)->unk_0a = 0x0E;
  ((WorkMotionView*)D_1F800044)->unk_04 = 1;
  shared = publishedWorkRecordState;
  *(u16*)(shared + 0x122) -= 2;
}
