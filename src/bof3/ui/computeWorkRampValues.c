#include "bof3/bof3.h"

/* The four derived cells of the UI work block 0x801DA028..0x801DA12D and the
 * weighted cell that closes the header at 0x801DA044: this body is their only
 * writer in the payload, and the leading textbin blob's caller at 0x801D1098
 * reloads 0x801DA044 as its sole reader. They lie inside the payload's trailing
 * `textbin` row, so the generated map already names them. */
extern u8 D_801DA02D; /* @source 0x801DA02D @kind data */
extern u8 D_801DA02E; /* @source 0x801DA02E @kind data */
extern u8 D_801DA02F; /* @source 0x801DA02F @kind data */
extern u8 D_801DA030; /* @source 0x801DA030 @kind data */
extern u8 D_801DA033; /* @source 0x801DA033 @kind data */
extern s32 D_801DA034; /* @source 0x801DA034 @kind data */
extern s32 D_801DA038; /* @source 0x801DA038 @kind data */
extern s32 D_801DA03C; /* @source 0x801DA03C @kind data */
extern s32 D_801DA040; /* @source 0x801DA040 @kind data */
extern s32 D_801DA044; /* @source 0x801DA044 @kind data */

/* @source 0x801D1EE8
 * @behavior Derived-value step of the SHISU UI work block: it folds four
 *           scaled ratios of the block's leading bytes into the signed cells
 *           0x801DA034, 0x801DA038, 0x801DA03C and 0x801DA040 and then
 *           accumulates a weighted total in 0x801DA044. The first fold takes
 *           four times the work byte 0x801DA033 as its divisor and five times
 *           the difference of the work bytes 0x801DA02D and 0x801DA030 as its
 *           numerator: when that divisor minus that numerator is above zero
 *           the cell takes one hundred times the numerator over the divisor,
 *           otherwise two hundred minus that quotient, and a zero divisor
 *           stores zero. The second fold takes the work byte 0x801DA02D as its
 *           divisor and four times the work byte 0x801DA02E as its numerator
 *           under the same rule and stores into 0x801DA038. The third is the
 *           plain product of the work byte 0x801DA030 with twenty-five plus
 *           fifty while two minus that byte is above zero, and one hundred
 *           fifty minus that product otherwise, stored into 0x801DA03C. The
 *           fourth takes the sum of the work bytes 0x801DA033 and 0x801DA02E
 *           as its divisor and the difference 0x801DA02D minus 0x801DA030 plus
 *           the work byte 0x801DA02F as its numerator under the same fold as
 *           the first, stored into 0x801DA040. Every one of the four cells is
 *           then clamped from negative to zero. The closing total clears
 *           0x801DA044, stores ten times 0x801DA034 times 0x801DA033, adds
 *           0x801DA02D times 0x801DA038 times 0x801DA03C over one hundred,
 *           replaces itself with that sum plus sixteen times 0x801DA040 over
 *           one hundred, and the body returns its low byte. No jal or table
 *           word of a labelled row names this span: the only call is the word
 *           at 0x801D1098 inside the payload's leading textbin blob, whose
 *           caller then reloads 0x801DA044 and grades it through the
 *           thresholds 51, 90, 120, 150, 170 and 180. The body takes no
 *           arguments, creates no frame and leaves the masked total in $v0.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 computeWorkRampValues(void)
{
    s32 *p;
    s32 *q;
    s32 n;
    s32 d;

    d = D_801DA033 * 4;
    n = (D_801DA02D - D_801DA030) * 5;
    if (d == 0) {
        D_801DA034 = 0;
    } else if (d - n > 0) {
        D_801DA034 = n * 100 / d;
    } else {
        D_801DA034 = 200 - n * 100 / d;
    }
    p = &D_801DA034;
    if (*p < 0) {
        *p = 0;
    }

    n = D_801DA02E * 4;
    d = D_801DA02D;
    if (d == 0) {
        D_801DA038 = 0;
    } else if (d - n > 0) {
        D_801DA038 = n * 100 / d;
    } else {
        D_801DA038 = 200 - n * 100 / d;
    }
    p = &D_801DA038;
    if (*p < 0) {
        *p = 0;
    }

    d = 2;
    if (d - D_801DA030 > 0) {
        D_801DA03C = D_801DA030 * 25 + 50;
    } else {
        D_801DA03C = 150 - D_801DA030 * 25;
    }
    p = &D_801DA03C;
    if (*p < 0) {
        *p = 0;
    }

    d = D_801DA033 + D_801DA02E;
    n = (D_801DA02D - D_801DA030) + D_801DA02F;
    if (d == 0) {
        D_801DA040 = 0;
    } else if (d - n > 0) {
        D_801DA040 = n * 100 / d;
    } else {
        D_801DA040 = 200 - n * 100 / d;
    }
    q = &D_801DA040;
    if (*q < 0) {
        *q = 0;
    }

    D_801DA044 = 0;
    D_801DA044 = D_801DA033 * 10 * D_801DA034;
    D_801DA044 = D_801DA044 + D_801DA02D * (D_801DA038 * D_801DA03C / 100);
    D_801DA044 = (D_801DA044 + *q * 16) / 100;
    return D_801DA044 & 0xFF;
}
