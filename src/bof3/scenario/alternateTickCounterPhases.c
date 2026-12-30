#include "bof3/bof3.h"

extern u8 scenarioWindowState;
extern u8 D_80146867;
extern u16 counter1; /* @source 0x80149328 */
/* Both writes to this shared counter are observable in the original. */
extern volatile u16 D_8014932A;
extern u8 D_80149333;

/* @source 0x801FCBDC
 * @behavior Alternates phases 0 and 1 in scenarioWindowState, advancing the byte
 * D_80146867 modulo 256 and resetting it when it reaches two. Each active
 * phase publishes mode 2 at D_80149333, writes counter 0x8014932A plus
 * (phase 0) or minus (phase 1) the unsigned byte step, then overwrites that
 * same counter with 0x80149328 plus the step. On the second tick it clears
 * both halfword counters, republishes mode 2 and toggles the phase. Other
 * phase values do nothing. The sole caller passes 10 and ignores the return.
 * @status exact
 * @match 100.00
 * @residual none
 */
void alternateTickCounterPhases(u8 step) {
    u8 *phase = &scenarioWindowState;

    switch (*phase) {
    case 0:
        D_80149333 = 2;
        D_80146867++;
        D_8014932A += step;
        D_8014932A = counter1 + step;
        if (D_80146867 == 2) {
            D_8014932A = 0;
            counter1 = 0;
            D_80149333 = 2;
            *phase = 1;
            D_80146867 = 0;
        }
        break;
    case 1:
        D_80149333 = 2;
        D_80146867++;
        D_8014932A -= step;
        D_8014932A = counter1 + step;
        if (D_80146867 == 2) {
            D_8014932A = 0;
            counter1 = 0;
            D_80149333 = 2;
            D_80146867 = 0;
            *phase = 0;
        }
        break;
    }
}
