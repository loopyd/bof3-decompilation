#include "bof3/bof3.h"

typedef struct ScenarioScena0700AngleSlot {
  s16 f0;
  s16 f1;
  s16 f2;
  s16 pad;
} ScenarioScena0700AngleSlot;

typedef struct ScenarioScena0700IndexEntry {
  u16 w0;
  u16 w1;
  u16 w2;
  u16 w3;
} ScenarioScena0700IndexEntry;

extern ScenarioScena0700AngleSlot D_800E595C[];
extern ScenarioScena0700IndexEntry D_800E6FF4[];
extern u8 D_800E7FF4[];
extern s32 D_800E81D8;
extern s32 D_800E81DC;
extern s32 D_800E81E0;

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 func_801786E8(s32 dot);
void func_80178818(void* arg0, void* arg1);

/* @source 0x801FA01C
 * @behavior Rebuilds the overlay's slot-angle state. It seeds record 0 of the
 * 0x800E595C 8-byte-stride table with 0, 0 and 0x1000, then fills 15 rows of 32
 * entries with (sin(row) * cos(col)) >> 12, (sin(row) * sin(col)) >> 12 and
 * cos(row) at 0x80-unit row and column angles, and writes 0, 0 and -0x1000 into
 * the following sentinel record. It then fills the 0x200 8-byte index entries at
 * 0x800E6FF4: the first row of 32 maps a column to 0, 0, column+1 and the next
 * column+1 (wrapping at 32); fourteen following rows map consecutive corners
 * across two row indices; the closing row maps the last row to 0x1E1. It seeds
 * the shared orientation triple at 0x800E81D8 through 0x800E81E0 with 0, 0x1000
 * and 0x1000 and passes the triple as both arguments of func_80178818. Finally it walks
 * all 0x1E2 records, dots each record's three signed halfwords with that triple
 * and stores into the 0x800E7FF4 byte table zero when the dot product is not
 * positive, otherwise func_801786E8's angle clamped to 0xFFF and shifted right
 * by 7. It takes no arguments, returns nothing, and its 0x38-byte frame keeps
 * $ra, $s0-$s7 and $fp.
 * Seeding the first record through the slot cursor before advancing it keeps
 * that cursor in $s5. Separate literal stores left $s5 and $s6 exchanged
 * (203/220 instructions at the same size).
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetSlotAngleState(void) {
  ScenarioScena0700AngleSlot* slot;
  ScenarioScena0700IndexEntry* entry;
  u8* colors;
  u16 row;
  u16 row_angle;
  u16 col_angle;
  u16 next;
  u16 i;
  s32 dot;

  slot = PSX_PTR(ScenarioScena0700AngleSlot, 0x800E595Cu);
  slot->f0 = 0;
  slot->f1 = 0;
  slot->f2 = 0x1000;
  slot++;
  row_angle = 0;
  row = 0;
  do {
    row_angle += 0x80;
    col_angle = 0;
    i = 0;
    do {
      slot->f0 =
          (mathSineFixed(row_angle) * mathCosineFixed(col_angle)) >> 12;
      slot->f1 =
          (mathSineFixed(row_angle) * mathSineFixed(col_angle)) >> 12;
      slot->f2 = mathCosineFixed(row_angle);
      col_angle += 0x80;
      i++;
      slot++;
    } while (i < 0x20);
    row++;
  } while (row < 0xF);
  slot->f0 = 0;
  slot->f1 = 0;
  slot->f2 = -0x1000;

  entry = PSX_PTR(ScenarioScena0700IndexEntry, 0x800E6FF4u);
  i = 0;
  do {
    if (i + 1 >= 0x20) {
      next = 0;
    } else {
      next = i + 1;
    }
    entry->w0 = entry->w1 = 0;
    entry->w2 = (u16)(i + 1);
    entry->w3 = (u16)(next + 1);
    entry++;
    i++;
  } while (i < 0x20);

  row = 0;
  do {
    i = 0;
    do {
      if (i + 1 >= 0x20) {
        next = 0;
      } else {
        next = i + 1;
      }
      entry->w0 = (u16)(i + row * 0x20 + 1);
      entry->w1 = (u16)(next + row * 0x20 + 1);
      entry->w2 = (u16)(i + (row + 1) * 0x20 + 1);
      entry->w3 = (u16)(next + (row + 1) * 0x20 + 1);
      entry++;
      i++;
    } while (i < 0x20);
    row++;
  } while (row < 0xE);

  i = 0;
  do {
    if (i + 1 >= 0x20) {
      next = 0;
    } else {
      next = i + 1;
    }
    entry->w0 = (u16)(i + row * 0x20 + 1);
    entry->w1 = (u16)(next + row * 0x20 + 1);
    entry->w2 = entry->w3 = 0x1E1;
    entry++;
    i++;
  } while (i < 0x20);

  (*PSX_PTR(s32, 0x800E81D8u)) = 0;
  (*PSX_PTR(s32, 0x800E81DCu)) = 0x1000;
  (*PSX_PTR(s32, 0x800E81E0u)) = 0x1000;
  func_80178818(PSX_PTR(s32, 0x800E81D8u), PSX_PTR(s32, 0x800E81D8u));

  colors = PSX_PTR(u8, 0x800E7FF4u);
  slot = PSX_PTR(ScenarioScena0700AngleSlot, 0x800E595Cu);
  i = 0;
  do {
    dot = (*PSX_PTR(s32, 0x800E81D8u)) * slot->f0 +
          (*PSX_PTR(s32, 0x800E81DCu)) * slot->f1 +
          (*PSX_PTR(s32, 0x800E81E0u)) * slot->f2;
    if (dot <= 0) {
      *colors = 0;
    } else {
      dot = func_801786E8(dot);
      if (dot >= 0x1000) {
        dot = 0xFFF;
      }
      *colors = (u8)(dot >> 7);
    }
    slot++;
    colors++;
    i++;
  } while (i < 0x1E2);
}
