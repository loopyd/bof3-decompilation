#include "bof3/bof3.h"
#include "world/gate_status.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */

/* @source 0x801F3ACC
 * @behavior Loads the shared gate byte areaMode and stores 0x4A into the
 * shared status halfword areaStatusCode while the gate byte is nonzero, and 0x49
 * when the gate byte is zero. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
WORLD_DEFINE_GATE_STATUS(stateWriteGateStatus, areaMode, areaStatusCode, 0x4A, 0x49)
