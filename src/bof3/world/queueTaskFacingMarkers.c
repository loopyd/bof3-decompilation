#include "bof3/bof3.h"

extern u8 D_80146867;

void func_801A4BC0(u32 arg0, u32 arg1, u32 arg2);

/* @source 0x801F2DF4
 * @behavior Queues the shared marker elements of the overlay's task-facing
 *           board through func_801A4BC0, reading the mode byte D_80146867 into
 *           its low two-bit choice and its bits 4-5 level. Two independent
 *           two-iteration walks each queue six elements: the walk selected by
 *           the choice places its first pair of channels on the coordinate
 *           0x3C or 0x40 with size 0 and its remaining elements with size 0x10,
 *           while the walk selected by the level places its first pair on
 *           coordinate 0x3E or 0x3A with size 0 and the rest on 0x3E or 0x3A
 *           with size 0x10. Each walk advances the coordinate by one on its
 *           second pass and queues channels 0xA, 0xB, 0xE and 0xF for the
 *           choice arms and 0x8, 0x9, 0xC and 0xD for the level arms.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueTaskFacingMarkers(void) {
  u8 mode;
  u8 choice;
  u8 level;
  u8 i;

  mode = D_80146867;
  choice = mode & 3;
  level = (u8)((mode & 0x30) >> 4);
  if (choice == 0) {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x3C, 0xA, 0);
      func_801A4BC0(i + 0x3C, 0xB, 0);
      func_801A4BC0(i + 0x40, 0xA, 0x10);
      func_801A4BC0(i + 0x40, 0xB, 0x10);
      func_801A4BC0(i + 0x3C, 0xE, 0x10);
      func_801A4BC0(i + 0x3C, 0xF, 0x10);
    }
  } else if (choice == 1) {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x40, 0xA, 0);
      func_801A4BC0(i + 0x40, 0xB, 0);
      func_801A4BC0(i + 0x3C, 0xA, 0x10);
      func_801A4BC0(i + 0x3C, 0xB, 0x10);
      func_801A4BC0(i + 0x3C, 0xE, 0x10);
      func_801A4BC0(i + 0x3C, 0xF, 0x10);
    }
  } else {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x3C, 0xE, 0);
      func_801A4BC0(i + 0x3C, 0xF, 0);
      func_801A4BC0(i + 0x40, 0xA, 0x10);
      func_801A4BC0(i + 0x40, 0xB, 0x10);
      func_801A4BC0(i + 0x3C, 0xA, 0x10);
      func_801A4BC0(i + 0x3C, 0xB, 0x10);
    }
  }
  if (level == 0) {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x3E, 0xC, 0);
      func_801A4BC0(i + 0x3E, 0xD, 0);
      func_801A4BC0(i + 0x3E, 0x8, 0x10);
      func_801A4BC0(i + 0x3E, 0x9, 0x10);
      func_801A4BC0(i + 0x3A, 0xC, 0x10);
      func_801A4BC0(i + 0x3A, 0xD, 0x10);
    }
  } else if (level == 1) {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x3E, 0x8, 0);
      func_801A4BC0(i + 0x3E, 0x9, 0);
      func_801A4BC0(i + 0x3E, 0xC, 0x10);
      func_801A4BC0(i + 0x3E, 0xD, 0x10);
      func_801A4BC0(i + 0x3A, 0xC, 0x10);
      func_801A4BC0(i + 0x3A, 0xD, 0x10);
    }
  } else {
    for (i = 0; i < 2; i++) {
      func_801A4BC0(i + 0x3A, 0xC, 0);
      func_801A4BC0(i + 0x3A, 0xD, 0);
      func_801A4BC0(i + 0x3E, 0xC, 0x10);
      func_801A4BC0(i + 0x3E, 0xD, 0x10);
      func_801A4BC0(i + 0x3E, 0x8, 0x10);
      func_801A4BC0(i + 0x3E, 0x9, 0x10);
    }
  }
}
