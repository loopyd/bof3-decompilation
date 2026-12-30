#include "bof3/bof3.h"

/* @source 0x80148208 @kind data */ extern u8 *D_80148208;
/* @source 0x801490A8 @kind data */ extern u16 D_801490A8;
/* @source 0x801490C7 @kind data */ extern s8 D_801490C7;
/* @source 0x801F363C @kind data */ extern u8 D_801F363C[];
/* @source 0x801F363D @kind data */ extern u8 D_801F363D[];

/* @source 0x801F2C04
 * @behavior Set the gate status halfword D_801490A8 to 0xFFFF, then copy row-table bytes D_801F363C/D_801F363D at index D_801490C7*2 into the D_80148208 struct fields at +0x18 and +0x1C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFromGateRow(void)
{
    D_801490A8 = 0xFFFF;
    FIELD_REF(s32, D_80148208, 0x18) = D_801F363C[D_801490C7 * 2];
    FIELD_REF(s32, D_80148208, 0x1C) = D_801F363D[PSX_REF(s8, 0x801490C7u) * 2];
}
