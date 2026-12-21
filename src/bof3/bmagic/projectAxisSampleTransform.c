#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body reads the cell once for the arm selection and
 * the angle byte, and again after the arm join for the position triplet,
 * because the rotator call between those sites may republish the pointer. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared screen matrix composed under the freshly built transform. This
 * target's generated undefined_syms_auto.txt row workRotationMatrix owns the address,
 * so no target-map row is needed. */
extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind unknown */

/* Shared rotator sample at 0x801782FC; its unsigned sample shifted right by
 * three yields the rotation element value in the 0x1000-per-turn scale. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* @source 0x801EEFD4
 * @behavior Pushes the GTE matrix stack and reads the scratchpad work-object
 *           pointer cell at 0x1F800044. Unsigned work byte 0x08 bit 0 selects
 *           which horizontal rotation axis turns: when the bit is set element
 *           0 is zero and element 1 takes the rotator sample of the low six
 *           bits of work byte 0x09 shifted left six and right three; when the
 *           bit is clear element 1 is zero and element 0 takes that sample.
 *           Element 2 is always zero. The cell is then re-read and the position
 *           triplet is built from work words 0x34 and 0x38 shifted right nine
 *           and biased by minus 0x4000, and half the negated signed halfword
 *           0x3E as a truncating signed division. RotTrans projects the
 *           position triplet into the translation field of a 0x20-byte scratch
 *           matrix while storing a flag word beside it, RotMatrix builds the
 *           matrix from the selected rotation triplet, MulMatrix2 composes the
 *           shared matrix at 0x801492E8 under it, and SetRotMatrix and
 *           SetTransMatrix publish the result. Takes no arguments and returns
 *           nothing; the 0x50-byte frame keeps $ra and $s0 across the matrix
 *           calls, and the matching PopMatrix sits in the caller, which no jal
 *           and no in-image word of this payload names. The body shares the
 *           transform tail and declaration style of this target's exact
 *           sibling projectTransformQuarterTurn at 0x801EFA18, whose statement
 *           order supplied the seed while the arm selection and the rotator
 *           sample argument come from this span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectAxisSampleTransform(
    void) {
  u8 *work;
  s16 position[3];
  s16 rotation[3];
  MATRIX object_work;
  long flag;

  PushMatrix();

  work = g_battle_work;
  if (work[0x08] & 1) {
    rotation[0] = 0;
    rotation[1] = (s16)((u32)mathSineFixed((work[0x09] & 0x3F) << 6) >> 3);
    rotation[2] = 0;
  } else {
    rotation[0] = (s16)((u32)mathSineFixed((work[0x09] & 0x3F) << 6) >> 3);
    rotation[1] = 0;
    rotation[2] = 0;
  }
  work = g_battle_work;
  position[0] = (s16)(*(s32 *)(work + 0x34) >> 9) - 0x4000;
  position[1] = (s16)(*(s32 *)(work + 0x38) >> 9) - 0x4000;
  position[2] = (s16)(-*(s16 *)(work + 0x3E) / 2);
  RotTrans((SVECTOR *)position, (VECTOR *)object_work.t, &flag);
  RotMatrix((SVECTOR *)rotation, (MATRIX *)&object_work);
  MulMatrix2(&workRotationMatrix, (MATRIX *)&object_work);
  SetRotMatrix((MATRIX *)&object_work);
  SetTransMatrix((MATRIX *)&object_work);
}
