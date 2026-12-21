#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches each active queued battle slot through its selected
 * handler while publishing the slot and associated local-work pointers.
 * @source 0x801E5824
 * @status exact
 * @match 100.00
 * @residual none
 */
void runQueuedSlotHandlers(void) {
  Battle03FourDispatchTable handlers = advanceWorkExtentTick;
  s32 i = 0;
  Battle03Handler* table = handlers.handlers;
  u8* slot = (u8*)queuedSlotStoreTable;
  s32 offset = 0;

  for (; i < 48; i++) {
    if (*(u8*)((u8*)queuedSlotStoreTable + offset) != 0u) {
      volatile Battle03LocalWork* work = (volatile Battle03LocalWork*)
          *(u32*)((u8*)queuedSlotStoreTable + offset + 0x74);

      queuedSlotState = (Battle03QueuedSlot*)slot;
      D_1F800044 = (Battle03LocalWork*)slot;
      battleCurrentLocalWork = work;
      table[slot[6]]();
    }
    slot += 0x78;
    offset += 0x78;
  }
}
