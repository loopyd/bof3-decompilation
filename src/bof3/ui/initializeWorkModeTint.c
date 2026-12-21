#include "bof3/ui/game00_internal.h"

extern s32 submitPositionEffect(void* arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* @source 0x8019651C */

/* @behavior Calls submitPositionEffect with the scratch work pointer and arguments 0, 0, 0, 1,
 * then stores its low return byte at workRecordCursorState + 0x93. Sets scratch flag bit
 * 0x20, the three signed tint channels at 0x5D-0x5F to -0x40, flag byte 0x5C
 * and handler byte 0x04 to 1, and decrements the workRecordCursorState countdown
 * halfword at 0x7E. The helper and return byte have no proven further role.
 * @source 0x801ACA14
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The 0x04 store reads the work pointer through its own local ahead of the 0x7E
 * countdown update. Re-reading the scratch pointer at the store point schedules
 * that load after the countdown store, and capturing it in the same local as the
 * tint channels moves the 0x5C store base off $v0.
 */
void initializeWorkModeTint(void) {
  struct GameWorkArea* work;
  struct GameWorkArea* tail;

  workRecordCursorState[0x93] = submitPositionEffect(g_game_work, 0, 0, 0, 1);
  g_game_work->flags_00 |= 0x20;
  work = g_game_work;
  work->unk_5F = -0x40;
  work->unk_5E = -0x40;
  work->unk_5D = -0x40;
  g_game_work->flags_5C = 1;
  tail = g_game_work;
  *(u16*)(workRecordCursorState + 0x7e) -= 1;
  tail->field_04 = 1;
}
