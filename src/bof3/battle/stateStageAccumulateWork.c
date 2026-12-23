#include "bof3/battle/battle15_internal.h"

/* @source 0x800AE640
 * @behavior increments battle work byte +0x0A while it is below 8; then
 * increments work byte +0x09, adds 2 to signed counter +0x10 and accumulates
 * that counter into halfword +0x30; when byte +0x09 reaches 0x0C it resets
 * counter +0x10 to -6 and increments work byte +0x01.
 * @status partial
 * @match 88.24
 * @residual +0x0048: sh of the total precedes the counter mask instead of sb
 *   of the counter. The mask and branch use $v1 instead of $a1, and sb takes
 *   the branch delay slot instead of sh. Both bodies are 136 bytes.
 */
void stateStageAccumulateWork(void)
{
    BattleWork *work;
    s32 value;
    u8 counter;
    u16 total;

    work = (BattleWork *)g_battle_work;
    if (work->unk_09[1] < 8) {
        counter = work->unk_09[1];
        work->unk_09[1] = counter + 1;
        work = (BattleWork *)g_battle_work;
    }
    counter = work->unk_09[0];
    value = work->unk_10 + 2;
    counter++;
    total = work->unk_30 + value;
    work->unk_09[0] = counter;
    work->unk_10 = value;
    work->unk_30 = total;
    if (counter == 0x0C) {
        u8 *current;

        current = g_battle_work;
        ((BattleWork *)current)->unk_10 = -6;
        current[1] = current[1] + 1;
    }
}
