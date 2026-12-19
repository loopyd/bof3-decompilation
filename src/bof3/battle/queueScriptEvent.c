#include "bof3/battle/battle03_internal.h"

/* @behavior resolves one event id from the `0x801eb09c` script table and queues the
 * standard event packet that plays it.
 * @source 0x801DEBC4
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueScriptEvent(u32 arg0, u32 arg1) {
  const u16* event_row;
  const u16* event_slot;
  const u16* event_table;
  u32        event_slot_offset;
  u32        event_row_index;
  u16        event_id;

  event_row_index = arg0 & 0xffu;
  event_table = scriptEventIds;
  event_row = &event_table[event_row_index * 10u];
  event_slot_offset = (arg1 & 0xffu) * 2u;
  event_slot = (const u16*)(event_slot_offset + (u32)event_row);

  do {
    event_id = *event_slot;
  } while (0);
  setupEventDispatchSlot(2u, 0u, 0u, 0x2du, resolveTextHandle(event_id));
}
