#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind unknown */

/* @source 0x801EF2F0
 * @behavior Pushes the GTE matrix stack and installs a transform built from the
 *           scratchpad work object at 0x1F800044. It seeds the rotation
 *           halfword triplet with 0x400, 0xE00 and the low five bits of the
 *           shared frame counter at 0x80143E6C shifted left seven, taking the
 *           counter xor 0x1F when work byte 0xB has bit 0 set. It fills the
 *           position halfword triplet from work words 0x34 and 0x38 shifted
 *           right nine and biased by minus 0x4000 and half the negated signed
 *           work halfword 0x3E, projects it with RotTrans into the translation
 *           field of a 0x20-byte scratch matrix while storing a flag word
 *           beside it, builds the matrix with RotMatrix from the rotation
 *           triplet, composes the shared matrix at 0x801492E8 under it with
 *           MulMatrix2, and publishes the result through SetRotMatrix and
 *           SetTransMatrix. Takes no arguments and returns nothing; the
 *           0x50-byte frame keeps $ra at 0x4C and $s0 at 0x48 across the matrix
 *           calls, and the caller at 0x801EEF34 pairs it with a PopMatrix.
 *           Shape evidence, not clone proof: the same 0xFC-byte body sits at
 *           emi/bmagic/magic166/03 0x801EF284 and differs only in the internal
 *           jump word, shifted by that span's -0x6C delta; a byte scan of the
 *           398 extracted payloads found no byte-identical twin, so clone is
 *           ineligible and the statement order was transcribed from the exact
 *           bmagic siblings stateProjectTransform and
 *           projectTransformQuarterTurn2. Every literal, cell and offset comes
 *           from this span's own bytes.
 *           The first seed with a bare rotation store measured 60 of 63
 *           instructions at 248 bytes against the original 252, first
 *           difference the work-cell reload hoisted above the sll/sh store;
 *           the inline parity spelling raised that to 61 of 63 at the same
 *           248 bytes, first difference the store moved into the fill of the
 *           load delay slot; wrapping the real rotation store in a
 *           single-execution do-while scope kept the following cell reload
 *           after the store and matched 63 of 63 at 252 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectWorkInstallTransform(void) {
  u8 *work;
  s16 position[3];
  s16 rotation[3];
  MATRIX object_work;
  u32 angle;
  long flag;

  PushMatrix();

  rotation[0] = 0x400;
  rotation[1] = 0xE00;
  if (g_battle_work[0xB] & 1) {
    angle = D_80143E6C ^ 0x1F;
  } else {
    angle = D_80143E6C;
  }
  do {
    rotation[2] = (s16)((angle & 0x1F) << 7);
  } while (0);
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
