#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind unknown */
extern u8 advanceFrontWorkSequence(void); /* @source 0x8014D978 */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* @source 0x801F0140
 * @behavior Calls 0x8014D978, adds 0x800 to work words 0x40 and 0x44, and
 * adds the ramped work word 0xC times the samples from 0x801782FC and
 * 0x801783C8 to work words 0x34 and 0x38. Both sample calls take work word
 * 0x14; the work pointer is reloaded after each call. When bit 0 of the
 * shared frame word at 0x80143E6C is set it steps work word 0xC: at 4 it
 * advances work byte 2, otherwise it decrements word 0xC. Callback at table
 * word 0x801F03B4, entry 1 of the work-byte-1 handler run at 0x801F03AC; no
 * arguments or result. Other field roles remain offset-based.
 *
 * The direct test of the shared frame cell inside the branch condition
 * measured 48 of 55 instructions at 228 bytes; reading the parity into a
 * local before the 0x38 store measured the exact 220 bytes, so the parity
 * read stays above that store.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepPositionPairRamp(void) {
    u8 *work;
    u8 *work2;
    u8 *work3;
    s32 sample;
    u32 parity;

    advanceFrontWorkSequence();
    work = g_battle_work;
    *(s32 *)(work + 0x40) += 0x800;
    *(s32 *)(work + 0x44) += 0x800;
    sample = mathSineFixed(*(s32 *)(work + 0x14));
    work2 = g_battle_work;
    *(s32 *)(work2 + 0x34) += sample * *(s32 *)(work2 + 0xC);
    sample = mathCosineFixed(*(s32 *)(work2 + 0x14));
    work3 = g_battle_work;
    parity = D_80143E6C & 1;
    *(s32 *)(work3 + 0x38) += sample * *(s32 *)(work3 + 0xC);
    if (parity) {
        if (*(s32 *)(work3 + 0xC) == 4) {
            work3[2]++;
        } else {
            *(s32 *)(work3 + 0xC) -= 1;
        }
    }
}
