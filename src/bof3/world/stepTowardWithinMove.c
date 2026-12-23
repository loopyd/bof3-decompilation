#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkRecord;
/* @source 0x80145E98 @kind unknown */
extern u8 recordGameModeTable;

void stateTurnAccumulateStep(
    void);

/* @source 0x801F5ECC
 * @behavior Turns the facing byte 0x08 of the work record published at the
 * scratchpad pointer cell 0x1F800044 one step toward the shared mode byte at
 * 0x80145E98. The two arguments are that facing and that mode. Both are masked
 * to their low byte and compared as a magnitude; a magnitude below three turns
 * directly, and otherwise the shorter arc is tried by lifting the smaller of
 * the two by eight and re-comparing the pair, so a facing of 0 turns to 7 and a
 * facing of 7 turns to 0. A magnitude of three or more on both arcs, or an
 * exact match, returns zero without touching memory. Otherwise the turn stores
 * -0x40 into the step word at record offset 0x14 when the mode lies below the
 * facing and 0x40 otherwise, stores the stepped facing at offset 0x08, masks
 * that byte to three bits, republishes it at 0x80145E98, rearms the countdown
 * byte at offset 0x09 with 8, runs the turn-step update at 0x801F5FF8, sets the
 * state byte at offset 0x01 to 2 and returns one.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepTowardWithinMove(
    s32 facing, s32 mode) {
  u8 turn;
  u8 target;
  u32 face;
  u32 mode8;
  s32 distance;

  turn = facing;
  target = mode;
  face = turn & 0xFF;
  mode8 = target & 0xFF;
  distance = face - mode8;
  if ((distance < 0 ? -distance : distance) >= 3) {
    s32 wrappedDistance;

    if (face < mode8) {
      turn = facing + 8;
    } else {
      target = mode + 8;
    }
    wrappedDistance = (turn & 0xFF) - (target & 0xFF);
    if ((wrappedDistance < 0 ? -wrappedDistance : wrappedDistance) >= 3) {
      return 0;
    }
  }
  if (turn != target) {
    if (target < turn) {
      FIELD_REF(s32, scratchpadWorkRecord, 0x14) = -0x40;
      scratchpadWorkRecord[8]--;
    } else {
      FIELD_REF(s32, scratchpadWorkRecord, 0x14) = 0x40;
      scratchpadWorkRecord[8]++;
    }
    scratchpadWorkRecord[8] &= 7;
    recordGameModeTable = scratchpadWorkRecord[8];
    scratchpadWorkRecord[9] = 8;
    stateTurnAccumulateStep();
    scratchpadWorkRecord[1] = 2;
    return 1;
  }
  return 0;
}
