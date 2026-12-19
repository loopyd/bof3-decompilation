#include "bof3/ui/game00_internal.h"

/*
 * @behavior Calls handler 1 of the world-slot record that queryCurrentWorldIndex
 * selects by the current world state ID from the eleven 0x1C-byte records at
 * 0x801C7F5C.
 * @source 0x8019A258
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorldSlotHandler1(void)
{
    worldSlotRecordTable[queryCurrentWorldIndex()].handlers[1]();
}
