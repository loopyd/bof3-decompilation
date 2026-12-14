#include "bof3/battle/battle03_internal.h"

/* @source 0x801D6C84
 * @behavior invokes the handler selected by the battle-state byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callLoaderSetupStep(void)
{
    loaderSetupHandlers[battleDispatchStep]();
}
