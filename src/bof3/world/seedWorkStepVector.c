#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * reads it before the frame is created, re-reads it after the distance call
 * and again after the countdown store, so the body binds one pointer per read. */
extern u8* workRecordSlot; /* @source 0x1F800044 @kind data */

/* First record position pair of the shared 0x98-byte work-record table at
 * 0x80147A58: 0x80147A8C is word 0x34 and 0x80147A90 word 0x38 of record 0. */
extern s32 D_80147A8C; /* @source 0x80147A8C @kind data */
extern s32 D_80147A90; /* @source 0x80147A90 @kind data */

/* Shared route-step table: entry i holds the first-coordinate step at
 * walkStepXTable and the second-coordinate step at walkStepYTable, two bytes per
 * entry, so the original indexes it with the route byte times two. Both step
 * bytes are read unsigned here and sign-extended at use. */
extern u8 walkStepXTable[]; /* @source 0x80181B00 @kind table */
extern u8 walkStepYTable[]; /* @source 0x80181B01 @kind table */

/* Record published through the global pointer cell at 0x80148210: byte 4
 * gates the step-vector seed. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* Shared fixed-point distance helper of the resident executable. */
s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* @source 0x801F3D3C
 * @behavior Route target step-vector seed. It reads the work record published
 *           at scratchpad pointer cell 0x1F800044, takes its signed word at
 *           byte 0x18 to select one 0x98-byte record of the shared table at
 *           0x80147A58 and takes its route byte at byte 8 masked with 0x7 to
 *           select the shared route-step entry at 0x80181B00 and 0x80181B01.
 *           It advances the upper halfword of that record position pair
 *           0x80147A8C/0x80147A90 by twice the signed route step while keeping
 *           both lower halfwords, subtracts the work record position pair at
 *           0x34 and 0x38, calls the shared distance helper at 0x8015477C on
 *           the advanced pair, and subtracts the work record halfword at 0x3E
 *           from that distance. Only while byte 4 of the record published at
 *           0x80148210 reads nonzero does it divide the two coordinate deltas
 *           and the sign-extended distance delta by 0x20, store 0x20 into the
 *           work countdown byte at 0x9 and store the three quotients into the
 *           work words at 0xC, 0x10 and 0x14. Takes no arguments and returns
 *           nothing; the 0x20-byte frame keeps $ra, $s0 and $s1 across the
 *           distance call.
 *
 * Name evidence: 0x80147A8C/0x80147A90 are the first record position pair of
 *           the 0x98-byte work-record table, 0x80181B00/0x80181B01 are the
 *           shared route-step table the same target cell steps 0x801F39E0 and
 *           0x801F3BC0 index the same way, 0x80148210 is the published work
 *           record pointer the neighbouring steps write, and the divided
 *           coordinate and distance deltas stored at 0xC/0x10/0x14 with the
 *           0x20 countdown byte at 0x9 are the seed of a 32-step vector.
 *
 * Shape: no byte-identical or near-identical twin exists. A scan of all 398
 *           extracted payloads under out/binaries found only this payload at
 *           offset 0x113C for the full 0x1AC-byte span, and a second scan with
 *           every jal word masked found only the same self-hit. The range
 *           opens with its own addiu sp and closes with jr ra, so the data and
 *           carve levers are ineligible, and the target-wide data-candidates
 *           report ranked no candidate. The body is seeded from the original
 *           bytes; the route lookup follows the same-target steps
 *           0x801F39E0 and 0x801F3BC0 and the position-word store uses the
 *           exact fixed-point treatment of the same shared position pair.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedWorkStepVector(void) {
  u8 route;
  s32 off;
  s32 posX;
  s32 posY;
  s32 x;
  s32 y;
  s32 dx;
  s32 dy;
  s32 delta;
  s32 qx;
  s32 qy;
  s32 qd;
  s32 count;

  route = workRecordSlot[8] & 7;
  off = *(s32*)(workRecordSlot + 0x18) * 0x98;
  posX = *(s32*)((u8*)&D_80147A8C + off);
  x = (posX & 0xFFFF) | (((posX >> 16) + ((s16)(walkStepXTable[route * 2] << 8) >> 7)) << 16);
  posY = *(s32*)((u8*)&D_80147A90 + off);
  y = (posY & 0xFFFF) | (((posY >> 16) + ((s16)(walkStepYTable[route * 2] << 8) >> 7)) << 16);
  dx = x - *(s32*)(workRecordSlot + 0x34);
  dy = y - *(s32*)(workRecordSlot + 0x38);
  delta = sampleMapHeight(x, y);
  delta -= *(u16*)(workRecordSlot + 0x3E);
  if (workCounterRecordState[4] != 0) {
    count = 0x20;
    qx = dx / count;
    qy = dy / count;
    qd = (s16)delta / count;
    workRecordSlot[9] = 0x20;
    *(s32*)(workRecordSlot + 0xC) = qx;
    *(s32*)(workRecordSlot + 0x10) = qy;
    *(s32*)(workRecordSlot + 0x14) = qd;
  }
}
