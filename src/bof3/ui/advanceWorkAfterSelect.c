#include "bof3/ui/game00_internal.h"

/* @source 0x801B7950
 * @behavior runs the shared work-area select service selectWorkSequence, then
 * advances the work-area handler index at offset 0x04 by one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceWorkAfterSelect(void)
{
    selectWorkSequence();
    g_game_work->field_04++;
}
