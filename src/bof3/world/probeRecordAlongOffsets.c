#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every access re-reads this cell,
 * because a byte store through the record may alias it. */
extern u8* D_1F800044;

/* Local stepped quad renderer at 0x801F36B4, lifted in this target as
 * renderLevelSteppedQuads, so only the prototype the call site needs is
 * declared here. */
void renderLevelSteppedQuads(s32 level);

/* Shared record probe of the main executable: it takes a fixed-point
 * coordinate pair and a mode word and answers the signed byte index of the
 * record it found there, negative when the position holds none. */
extern s32 func_801BE0C0(s32 x, s32 y, u8 mode);

/* Record pointer cell of the shared main executable that publishes the record
 * this handler adopts; byte +0x13C of that record indexes the slot flag table
 * 0x80144974. */
extern u8* publishedWorkRecordState; /* @source 0x80146250 @kind unknown */

/* Shared record table of the main executable based at 0x80145E90: the probe
 * answer scales by 0x140 bytes per record. Byte +0x13C of a record indexes the
 * slot flag table. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */

/* Slot flag view of the shared record table at 0x80144974: each record is 0xA4
 * bytes and the only field this function reads is the halfword at offset 0,
 * tested for bit 0x20. The index is the byte at 0x13C of the record published
 * at 0x80146250. */
typedef struct SlotFlagView {
  u16 flags_00;
  u8 unk_02[0xA2];
} SlotFlagView;

/* @source 0x80144974 @kind table */
extern SlotFlagView inputRecordFlagTable[];

/* Shared record gate of the main executable; a nonzero low byte skips the
 * flag lookup and the two follow-up calls. */
extern s32 func_801C38F4(u8 id, s32 mode, s32 count);

/* Shared presentation services of the main executable: one call gated by the
 * slot flag bit and one unconditional follow-up. */
extern void func_801C308C(s32 mode);

extern void func_801C2E34(s32 cue);

/* @source 0x801F3490
 * @behavior Entry 3 of the state-byte-+0x02 dispatch table at 0x801F3948 that
 *           the dispatcher 0x801F3264 indexes. It walks its two probe steps
 *           with an index running from 0 to 1: each step re-reads the work
 *           record published by the scratchpad pointer cell 0x1F800044 and
 *           hands two shifted positions to the shared record probe
 *           func_801BE0C0, the record's position word pair +0x34 and +0x38
 *           advanced by the index plus one times its direction words +0x0C and
 *           +0x10 shifted up sixteen, with mode zero. A negative answer skips
 *           the step; otherwise the answer scales by 0x140 bytes from the
 *           shared record base 0x80145E90 to give the candidate record, which
 *           the step saves the previous work pointer for and publishes both
 *           through the shared record cell 0x80146250 and into the scratchpad
 *           work cell. It passes the candidate's byte +0x13C with mode 3 and
 *           count 8 to func_801C38F4: a nonzero low byte restores the saved
 *           work pointer and skips the rest of the step. Otherwise it re-reads
 *           the published cell and tests bit 0x20 of the slot flag halfword at
 *           0x80144974 indexed by that byte: when the bit is clear it calls
 *           func_801C308C with mode 2, then always calls func_801C2E34 with cue
 *           5 and restores the saved work pointer. After the two steps it
 *           passes the constant level 7 to the local stepped quad renderer at
 *           0x801F36B4, increments the work record's countdown byte +0x09 and,
 *           once that byte reaches 0x1F, clamps it to 0x1F and bumps the
 *           dispatch state byte +0x02. Takes no arguments and returns nothing;
 *           the 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 and $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void probeRecordAlongOffsets(void) {
  u8* source;
  u8* record;
  u8* saved;
  u8* countdown;
  u8* step;
  u8* state;
  u8* candidate;
  s8 target;
  s32 offset;
  s32 i;
  u8 index;

  for (i = 0; i < 2; i++) {
    source = D_1F800044;
    target = (s8)func_801BE0C0(
        *(s32*)(source + 0x34) + (i + 1) * (*(s32*)(source + 0xC) << 16),
        *(s32*)(source + 0x38) + (i + 1) * (*(s32*)(source + 0x10) << 16), 0);
    if (target < 0) {
      continue;
    }
    offset = ((target << 2) + target) << 6;
    saved = D_1F800044;
    record = &partyWorkRecordTable[offset];
    publishedWorkRecordState = record;
    D_1F800044 = record;
    if ((func_801C38F4(record[0x13C], 3, 8) & 0xFF) == 0) {
      candidate = publishedWorkRecordState;
      index = candidate[0x13C];
      if ((inputRecordFlagTable[index].flags_00 & 0x20) == 0) {
        func_801C308C(2);
      }
      func_801C2E34(5);
    }
    D_1F800044 = saved;
  }
  renderLevelSteppedQuads(7);
  countdown = D_1F800044;
  countdown[9]++;
  step = D_1F800044;
  if (step[9] >= 0x1F) {
    step[9] = 0x1F;
    state = D_1F800044;
    state[2]++;
  }
}
