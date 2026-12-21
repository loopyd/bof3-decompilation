#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * own map row. The original materialises it once with a `lui 0x1F80` plus a
 * load at displacement 0x44 ahead of the frame setup and reuses that one base
 * for the three position-word loads. */
/* @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkPointer;

extern int rand(void);

/* Shared phase samplers: mathCosineFixed and mathSineFixed return the angular
 * sample of the handed phase for the x and y components of the entry's corner
 * offset SVECTORs. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared GTE matrix helpers of the main executable: func_801AFF64 seeds the
 * scratch rotation matrix and the three rotation helpers post-multiply one
 * axis each, the middle one through the negated angle. */
void func_801AFF64(void* arg0);
void func_80179C58(s32 arg0, MATRIX* arg1);
void func_80179DF8(s32 arg0, MATRIX* arg1);
void func_80179F98(s32 arg0, MATRIX* arg1);

/* @source 0x801F4A68
 * @behavior Per-entry seeder for the 0x20 entries of the 0x2C-byte-stride
 *   effect table at 0x800E5504, run once per entry by the neighbouring
 *   handler entry 0 seedEffectEntryTable (0x801F3E48). It copies the
 *   scratchpad work object's position words +0x34/+0x38/+0x3C into the entry
 *   words +0x00/+0x04/+0x08, seeds the entry's two corner offset SVECTORs at
 *   +0x10 and +0x18 from the shared angular pair mathCosineFixed and
 *   mathSineFixed at +0x20 and -0x20 with their third halfwords cleared, takes
 *   three random angles (rand() & 0xFFF, rand() & 0x3FF and rand() & 0xFFF),
 *   builds the scratch rotation matrix through func_801AFF64 and the three
 *   rotation helpers func_80179C58, func_80179DF8 with the middle angle
 *   negated and func_80179F98, and rotates both corner offset SVECTORs in
 *   place through ApplyMatrixSV. It arms the entry scale halfword at +0x28 to
 *   (rand() & 0xF) + 1 and clears the entry halfwords at +0x20, +0x22, +0x24
 *   and +0x2A. Takes the entry base as its only argument and returns nothing;
 *   the 0x40-byte frame keeps $ra at 0x3C and $s0 at 0x38 above the scratch
 *   matrix at +0x10 and the three angle halfwords at +0x30/+0x32/+0x34.
 *
 *   Shape evidence: this span holds the same statement order as the exact
 *   sibling stateCornerRotationScale (0x801F3E90 of this payload's sibling
 *   module) and the exact world sibling seedEffectEntryFrom (0x801F4394 of
 *   emi/world04/area188/13), differing from them in the corner seeds
 *   (+0x20/-0x20 here), the middle angle mask (0x3FF with no -0x400), the
 *   scale mask ((rand() & 0xF) + 1) and the zeroed +0x2A halfword, so the
 *   bytes are not identical and clone is ineligible.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedEffectEntryRotation(u8* entry) {
  u8* work;
  MATRIX matrix;
  s16 angle[3];

  work = scratchpadWorkPointer;
  FIELD_REF(u32, entry, 0x00u) = FIELD_REF(u32, work, 0x34u);
  FIELD_REF(u32, entry, 0x04u) = FIELD_REF(u32, work, 0x38u);
  FIELD_REF(u32, entry, 0x08u) = FIELD_REF(u32, work, 0x3cu);

  angle[0] = (s16)(rand() & 0xfff);
  angle[1] = (s16)(rand() & 0x3ff);
  angle[2] = (s16)(rand() & 0xfff);

  FIELD_REF(s16, entry, 0x10u) = (s16)mathCosineFixed(0x20);
  FIELD_REF(s16, entry, 0x12u) = (s16)mathSineFixed(0x20);
  FIELD_REF(s16, entry, 0x14u) = 0;
  FIELD_REF(s16, entry, 0x18u) = (s16)mathCosineFixed(-0x20);
  FIELD_REF(s16, entry, 0x1au) = (s16)mathSineFixed(-0x20);
  FIELD_REF(s16, entry, 0x1cu) = 0;

  func_801AFF64(&matrix);
  func_80179C58(angle[0], &matrix);
  func_80179DF8(-angle[1], &matrix);
  func_80179F98(angle[2], &matrix);

  ApplyMatrixSV(&matrix, (SVECTOR*)(entry + 0x10), (SVECTOR*)(entry + 0x10));
  ApplyMatrixSV(&matrix, (SVECTOR*)(entry + 0x18), (SVECTOR*)(entry + 0x18));

  FIELD_REF(s16, entry, 0x28u) = (s16)((rand() & 0xf) + 1);
  FIELD_REF(s16, entry, 0x20u) = 0;
  FIELD_REF(s16, entry, 0x22u) = 0;
  FIELD_REF(s16, entry, 0x24u) = 0;
  FIELD_REF(s16, entry, 0x2au) = 0;
}
