#include "bof3/bof3.h"

extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */
extern s8 D_801DB0B8;   /* @source 0x801DB0B8 @kind data */

extern void drawCardFaceTile(s16 x, s16 y, u8 tile);

/* @source 0x801D4EA4
 * @behavior Draws the three card slots of one row through drawCardFaceTile at the
 *           same x, x + 0x20 and x + 0x40 left edges the sibling drawCardSlotRow
 *           uses, each slot 0x20 by 0x28. Unlike that sibling the tile id of
 *           slot i is byte i of the five-byte record that starts three bytes
 *           into the 0x801DB080 run selected by hand, so a whole run of three
 *           faces is drawn for the record (hand * 5 + 3) & 0xFF. The slot whose
 *           index equals the signed byte at 0x801DB0B8 is drawn eight pixels
 *           higher when raised is nonzero; every other slot, and every slot of a
 *           zero raised call, keeps row y. Nothing is written and no value is
 *           returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCardRaisedCard(s32 x, s16 y, u8 hand, u8 raised) {
    u8 base;
    s32 i;

    base = (u8)(hand * 5 + 3);
    for (i = 0; i < 3; i++) {
        if (D_801DB0B8 == i && (u8)raised != 0) {
            drawCardFaceTile((s16)(x + i * 0x20), (s16)(y - 8), D_801DB080[base + i]);
        } else {
            drawCardFaceTile((s16)(x + i * 0x20), (s16)y, D_801DB080[base + i]);
        }
    }
}
