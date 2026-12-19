#include "bof3/battle/battle03_internal.h"
extern void queueUnprojectedActiveWork(void); /* @source 0x8014D4E0 */

/* @source 0x801E6AA0
 * @behavior Copies the three completion handlers at 0x801D0F38 to the stack and
 * runs the one selected by byte +0x01 of the work object published at
 * 0x1F800044, then calls queueUnprojectedActiveWork when that object's byte +0x00 has bit 0
 * set.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchCompletionHandler(void)
{
    Battle03DispatchTable handlers;

    handlers = completionHandlersTable;
    handlers.handlers[battleWork[1]]();
    if ((battleWork[0] & 1) != 0) {
        queueUnprojectedActiveWork();
    }
}
