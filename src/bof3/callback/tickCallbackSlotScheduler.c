#include "bof3/core/slus_internal.h"

/* @source 0x80143D40 @kind bss */
extern GameCallbackSlot* volatile gameCallbackSlotCursor;
extern GameCallbackSlot           gameCallbackSlotTable[4];

/* @behavior walks the EXE callback slot table, opens ready threads, decrements
 * yield timers, and switches into any thread whose slot reached dispatch state.
 * @source 0x8014B73C
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickCallbackSlotScheduler(void) {
  GameCallbackSlot* top_slot;
  GameCallbackSlot* open_slot;
  GameCallbackSlot* dispatch_slot;
  GameCallbackSlot* next_slot;
  s32               state;
  u16               idle;

  gameCallbackSlotCursor = gameCallbackSlotTable;
  idle = GAME_CALLBACK_SLOT_STATE_IDLE;

  do {
    top_slot = gameCallbackSlotCursor;
    state = top_slot->state;

    switch (state) {
      case GAME_CALLBACK_SLOT_STATE_OPEN:
        EnterCriticalSection();
        open_slot = gameCallbackSlotCursor;
        gameCallbackSlotCursor->thread_id =
            OpenTh((long (*)())open_slot->callback, open_slot->open_arg,
                   open_slot->open_arg_2);
        ExitCriticalSection();
        goto dispatch;

      case GAME_CALLBACK_SLOT_STATE_YIELD:
        if (--top_slot->countdown != 0u) {
          break;
        }
        goto dispatch;

      case GAME_CALLBACK_SLOT_STATE_SWITCH:
      dispatch:
        dispatch_slot = gameCallbackSlotCursor;
        dispatch_slot->state = idle;
        ChangeTh(dispatch_slot->thread_id);
        break;

      default:
        break;
    }

    next_slot = gameCallbackSlotCursor + 1;
    gameCallbackSlotCursor = next_slot;
  } while (next_slot < gameCallbackSlotTable + 4);
}
