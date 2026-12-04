#include "bof3/ui/game00_internal.h"

/* @behavior stores mode 5 when the scenario ID is not 2.
 * @source 0x801AD9C4
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSelectWorkHandler(void) {
    if (D_80143BB0 == 2) {
        return;
    }

    g_game_work->field_04 = 5;
}
