#include "bof3/ui/game00_internal.h"

/* @behavior dispatches through the handler table at recordCallbackHandlerTable indexed by the
 * work byte at 0x7A, passing exeFlagBank as the second argument.
 * @source 0x801A86D4
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchRecordCallback(GameIndexedWork* work) {
  return recordCallbackHandlerTable[work->handler_index_7A](work, exeFlagBank);
}
