#include "bof3/ui/game00_internal.h"

/*
 * @behavior Calls handler 2 of the world-slot record that queryCurrentWorldIndex
 * selects by the current world state ID from the eleven 0x1C-byte records at
 * 0x801C7F5C; the sibling dispatchers 0x8019A210/0x8019A258/0x8019A2E8/
 * 0x8019A370 call handlers 0, 1, 3 and 4 of the same record.
 * @source 0x8019A2A0
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorldSlotHandler2(void)
{
    worldSlotRecordTable[queryCurrentWorldIndex()].handlers[2]();
}
