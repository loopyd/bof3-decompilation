#include "bof3/bof3.h"

/* Work-record pointer cell at the tail of this overlay's data block, the same
 * cell the dispatcher at 0x801EF340, the clear at 0x801F03B0 and the step
 * handler at 0x801F0220 read. Splat binds the address through this target's
 * generated undefined_syms_auto.txt row, so no map row is needed. The original
 * re-materialises the cell for every access because the byte stores through the
 * loaded pointer may alias the cell itself. */
extern u8 *D_801F1054; /* @source 0x801F1054 @kind data */

/* Shared battle work pointer in main RAM, outside this overlay's image. Splat
 * binds the address through the generated undefined_syms_auto.txt row, so no
 * map row is needed. The two position reads take word fields, so the local
 * declaration keeps the byte view only. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8, the same pair the step
 * handlers at 0x801EFF18 and 0x801F0220 hand the record angle to. Both
 * addresses keep their generated undefined_funcs_auto.txt rows. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F00F0
 * @behavior Step handler of the bmagic effect record published through the
 * pointer cell at 0x801F1054 and selected by record byte 0x02 through the
 * five-entry handler run at 0x801F0440. It reads the shared battle work byte
 * 0x02 through 0x801EB4E0 and branches on that byte equalling three: when it
 * does it adds four to the record byte 0x0B and 0x40 to the record halfword
 * angle at offset 0x0E, otherwise it adds one to the record byte 0x0B and 0x20
 * to the same angle. Both arms mask the sum to twelve bits and store it back
 * at offset 0x0E through the record pointer loaded for the second read, so each
 * arm reads the cell twice. The masked halfword is then read as a signed
 * halfword through a fresh cell read and handed to the shared rotator at
 * 0x801782FC; the rotator result shifted left five is added to the shared
 * battle word at 0x801EB4E0 offset 0x34 and stored in the record word at offset
 * 0x10 by the delay slot of the second rotator call at 0x801783C8. That second
 * rotator receives the record signed halfword at offset 0x0E, and its result
 * shifted left five is added to the shared battle word at offset 0x38 and
 * stored in the record word at offset 0x14, the store filling the branch delay
 * slot after the countdown test. The function then decrements the record byte
 * at offset 0x0A and, when that countdown reaches zero, advances the record
 * step byte at offset 0x02 through a fresh cell read. The 0x130-byte body runs
 * in a 0x18-byte frame that keeps only $ra, takes no arguments and returns
 * nothing. The neighbouring exact body at 0x801F0220 shares the statement shape
 * but differs in fourteen words, including the byte 0x0B literal, the countdown
 * offset and its own tail; it is shape evidence only, so this source was seeded
 * from the original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepAngleCountdownAdvance(void) {
  u8 *record;
  u8 *record2;
  u8 *record3;
  u8 *record4;
  u8 *record5;
  s32 angle;
  s32 step;
  u32 position;

  if (FIELD_REF(u8, battleCurrentLocalWork, 0x02) == 3) {
    record = D_801F1054;
    FIELD_REF(u8, record, 0x0B) += 4;
    record2 = D_801F1054;
    angle = FIELD_REF(u16, record2, 0x0E) + 0x40;
  } else {
    record = D_801F1054;
    FIELD_REF(u8, record, 0x0B)++;
    record2 = D_801F1054;
    angle = FIELD_REF(u16, record2, 0x0E) + 0x20;
  }
  angle &= 0xFFF;
  FIELD_REF(u16, record2, 0x0E) = angle;
  record3 = D_801F1054;
  step = mathSineFixed((s32)FIELD_REF(s16, record3, 0x0E));
  record4 = D_801F1054;
  FIELD_REF(u32, record4, 0x10) =
      FIELD_REF(u32, battleCurrentLocalWork, 0x34) + (step << 5);
  step = mathCosineFixed((s32)FIELD_REF(s16, record4, 0x0E));
  record5 = D_801F1054;
  position = FIELD_REF(u32, battleCurrentLocalWork, 0x38);
  FIELD_REF(u32, record5, 0x14) = position + (step << 5);
  if (--FIELD_REF(u8, record5, 0x0A) == 0) {
    FIELD_REF(u8, D_801F1054, 0x02)++;
  }
}
