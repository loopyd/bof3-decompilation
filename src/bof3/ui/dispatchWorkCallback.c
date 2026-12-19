#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801ACE10
 * @behavior Dispatches a work callback selected by the active record or argument.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkCallback(s32 arg0) {
  s32 index;
  void (**callbacks)(s32, s32);

  index = workRecordCursorState[0x94] & 0x7F;
  if ((s8)index != 0x7F) {
    callbacks = *(void (***)(s32, s32))((u8 *)selectedRecordPointerTable[D_80143F00] + 0x3C);
    callbacks[index](arg0, index);
  } else {
    (*(void (**)(s32, s32))((u8 *)workCallbackFallbackTable + (s32)(s16)arg0 * 4))(arg0, index);
  }
}
