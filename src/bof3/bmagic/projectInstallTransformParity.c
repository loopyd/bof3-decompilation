#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body reads the cell once for work byte 0xB and
 * again for the position group after the rotation selection, matching the
 * two materialisations the original emits. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared frame parity word in main RAM, bound through the shared target map.
 * The original loads it as a word and selects either its low five bits or
 * those bits toggled with 0x1F according to work byte 0xB bit 0, then scales
 * the result into a 12-bit turn. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared screen matrix composed under the freshly built work-object transform.
 * This target's generated auto-symbol row binds the address, so no target-map
 * row is added. */
extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind unknown */

/* @source 0x801EF284
 * @behavior Transform installer called from dispatchDrawPop at 0x801EEF94
 *           with no arguments. It pushes the GTE matrix stack, sets the
 *           rotation triplet's first two halfwords to 0x400 and 0xE00, and
 *           sets its third to the low five bits of shared parity word
 *           0x80143E6C toggled with 0x1F when work byte 0xB bit 0 is set,
 *           shifted left seven into a 12-bit turn. It then reads the work
 *           record through a second cell read at 0x1F800044 and builds the
 *           position triplet from work words 0x34 and 0x38 shifted right nine
 *           and biased by minus 0x4000, and from half the negation of signed
 *           halfword 0x3E rounded toward zero. RotTrans projects the position
 *           triplet into the translation field of the 0x20-byte stack matrix
 *           with a flag word beside it, RotMatrix turns the rotation triplet
 *           into that matrix, MulMatrix2 composes the shared screen matrix at
 *           0x801492E8 under it, and SetRotMatrix and SetTransMatrix publish
 *           the result. Takes no arguments, returns nothing, and the
 *           0x50-byte frame keeps $ra at 0x4C and $s0 at 0x48 across the
 *           matrix calls.
 *           Shape evidence, not clone proof: the same 0xFC-byte body sits at
 *           emi/bmagic/magic158/03 0x801EF2F0 and differs from this span only
 *           in its internal jump word, shifted by that span's delta; a byte
 *           scan of the extracted payloads found no byte-identical twin, so
 *           clone is ineligible. That twin's exact source supplies the
 *           if/else angle selection and the single-execution do-while scope
 *           around the rotation store; every literal, cell and offset comes
 *           from this span's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectInstallTransformParity(void) {
  u8 *work;
  s16 objectPosition[3];
  s16 objectRotation[3];
  MATRIX object_work;
  u32 angle;
  long flag;

  PushMatrix();

  objectRotation[0] = 0x400;
  objectRotation[1] = 0xE00;
  if (g_battle_work[0xB] & 1) {
    angle = D_80143E6C ^ 0x1F;
  } else {
    angle = D_80143E6C;
  }
  do {
    objectRotation[2] = (s16)((angle & 0x1F) << 7);
  } while (0);
  work = g_battle_work;
  objectPosition[0] = (s16)(*(s32 *)(work + 0x34) >> 9) - 0x4000;
  objectPosition[1] = (s16)(*(s32 *)(work + 0x38) >> 9) - 0x4000;
  objectPosition[2] = (s16)(-*(s16 *)(work + 0x3E) / 2);
  RotTrans((SVECTOR *)objectPosition, (VECTOR *)object_work.t, &flag);
  RotMatrix((SVECTOR *)objectRotation, (MATRIX *)&object_work);
  MulMatrix2(&workRotationMatrix, (MATRIX *)&object_work);
  SetRotMatrix((MATRIX *)&object_work);
  SetTransMatrix((MATRIX *)&object_work);
}
