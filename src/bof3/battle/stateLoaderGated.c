#include "bof3/battle/battle03_internal.h"

/* @behavior advances the battle state dispatcher after the EXE-side loader
 * is ready and its gate is enabled.
 * @source 0x801D6D90
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateLoaderGated(void)
{
    if (func_80162D00() != 0 && GAME_FRONT_PAD_STATE != 0) {
        volatile u8* state = &battleDispatchStep;

        *state += 1;
    }
}
