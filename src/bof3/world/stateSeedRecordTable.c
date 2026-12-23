#include "bof3/bof3.h"

/* @source 0x800E5500 @kind unknown */
extern u16 vertexTwistAngle;
/* @source 0x800E5502 @kind unknown */
extern u8 vertexTwistAdvancing;

typedef struct WorkTable64Record {
  s32 position_x_00;
  s32 position_y_04;
  s32 position_z_08;
  s32 unk_0c;
  s32 vertex_a_x_10;
  s32 vertex_a_y_14;
  s32 vertex_a_z_18;
  s32 unk_1c;
  s32 vertex_b_x_20;
  s32 vertex_b_y_24;
  s32 vertex_b_z_28;
  s32 unk_2c;
  u16 angle_30;
  u16 unk_32;
} WorkTable64Record;

/* @source 0x801F41B4
 * @behavior Clears the shared halfword at 0x800E5500 and byte at 0x800E5502,
 *           then seeds 64 records at 0x800E4800 with stride 0x34. Each record
 *           receives the scratch work record's words +0x34/+0x38/+0x3C at
 *           +0/+4/+8 and a cleared halfword at +0x30. Takes no arguments
 *           and returns nothing; the word values are reread on each iteration.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedRecordTable(void) {
  WorkTable64Record* entry;
  u8 i;
  s32* work;

  entry = PSX_PTR(WorkTable64Record, 0x800E4800u);
  i = 0;
  work = SPAD_PTR_SLOT(s32, 0x44);
  vertexTwistAngle = 0;
  vertexTwistAdvancing = 0;
  do {
    entry->position_x_00 = work[13];
    entry->position_y_04 = work[14];
    entry->position_z_08 = work[15];
    entry->angle_30 = 0;
    entry++;
    i++;
  } while (i < 0x40);
}
