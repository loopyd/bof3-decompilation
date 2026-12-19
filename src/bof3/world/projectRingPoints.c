#include "bof3/bof3.h"

/* Shared projection setup helper at 0x801AFE18: fills the 0x20-byte projection
 * scratch handed as its only argument. Declared plain; the tag is on the
 * declaration itself because this is an out-of-payload callee prototype. */
extern void func_801AFE18(void* arg0); /* @source 0x801AFE18 */

/* Shared projector at 0x801AFF04: projects the three-word point handed as arg0
 * into the screen pair at arg1. */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 */

/* Shared 12-bit angular pair at 0x801783C8 and 0x801782FC: the first returns
 * the sine and the second the cosine of the passed phase in the fixed-point
 * scale the >> 4 products below undo. */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* @source 0x801F30B0
 * @behavior Work-record ring projector called by every state handler of this
 *           overlay with the record base published in D_801F44A0. It fills the
 *           0x20-byte projection scratch through func_801AFE18, projects the
 *           point at +0x00 into the screen pair at +0x24 and the point at
 *           +0x10 into the screen pair at +0x28 through func_801AFF04, then
 *           walks sixteen ring steps starting at phase zero and advancing by
 *           0x100 over the 65536-unit turn. Each step takes the signed halfword
 *           at +0x20 multiplied by the sine into the +0x10 word and by the
 *           cosine into the +0x14 word, both shifted right four, adds them to
 *           those two record words and copies the +0x18 word unchanged, then
 *           projects that three-word point into the ring pair at +0x2C plus
 *           four times the ring index. The loop index is a 32-bit counter whose
 *           two uses carry an 8-bit cast, the destination index and the
 *           unsigned bound 0x10. Takes the record base as its only argument and
 *           returns nothing; its 0x58-byte frame holds the 0x10-byte point,
 *           the 0x20-byte scratch at sp+0x20 and $ra, $s0..$s3 at 0x50..0x40.
 *           The roles come from the bytes: the projected pairs at +0x24, +0x28
 *           and +0x2C are the inputs the fan drawer renderFacingAroundPoint
 *           and the ring band drawer renderRingQuadBands read, and the +0x20
 *           halfword is the radius the state-3 handler stateExpandRingRadius
 *           advances and clamps.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectRingPoints(u8* record) {
  VECTOR point;
  u8 scratch[0x20];
  u16 angle;
  s32 i;

  func_801AFE18(scratch);
  func_801AFF04(record, record + 0x24);
  func_801AFF04(record + 0x10, record + 0x28);
  i = 0;
  angle = 0;
  do {
    point.vx = *(s32*)(record + 0x10) +
        (((s32)*(s16*)(record + 0x20) * mathCosineFixed(angle)) >> 4);
    point.vy = *(s32*)(record + 0x14) +
        (((s32)*(s16*)(record + 0x20) * mathSineFixed(angle)) >> 4);
    point.vz = *(s32*)(record + 0x18);
    func_801AFF04(&point, record + ((u8)i * 4 + 0x2C));
    i++;
    angle += 0x100;
  } while ((u8)i < 0x10u);
}
