#include "bof3/bof3.h"

void clearQueuedSlotState(void);

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original builds the cell address separately for
 * each update group (the optional byte 0xA step, the byte 9 advance and the
 * byte 0x5D channel decrement) because a store through the loaded pointer may
 * alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer cell in main RAM at 0x801EB4E0, outside
 * this overlay image and already bound by the generated undefined-syms map. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-RAM flag word whose low bit gates the optional byte 0xA step. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* @source 0x801EF0F0
 * @behavior Per-frame work handler selected through the handler table at
 *           0x801EF770. When bit 0 of the shared word at 0x80143E6C is set it
 *           reads the scratchpad work pointer cell at 0x1F800044 and advances
 *           work byte 0xA by one only while that byte is below 0x20. It then
 *           re-reads the cell to advance work byte 9 by one and re-reads it
 *           again to decrement the signed tint channel byte 0x5D, testing the
 *           stored byte through its signed view. When that channel reaches zero
 *           it loads the shared record pointer cell at 0x801EB4E0, decrements
 *           the record's byte 0xB and invokes clearQueuedSlotState with the
 *           store filling the call delay slot. Takes no arguments, returns
 *           nothing and reads or writes no other state; the 0x18-byte frame
 *           keeps only $ra at 0x10 across the call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceTintCountdown(void) {
  u8 *work;
  s8 channel;

  if (D_80143E6C & 1) {
    if (g_battle_work[0xA] < 0x20) {
      g_battle_work[0xA] = g_battle_work[0xA] + 1;
    }
  }
  g_battle_work[9] = g_battle_work[9] + 1;
  work = g_battle_work;
  channel = work[0x5D] - 1;
  work[0x5D] = channel;
  if (channel == 0) {
    u8 *object;

    object = battleCurrentLocalWork;
    object[0xB]--;
    clearQueuedSlotState();
  }
}
