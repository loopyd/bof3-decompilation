#include "bof3/bof3.h"

extern u8 *D_80148208; /* @source 0x80148208 @kind data */
extern u16 D_801490A8; /* @source 0x801490A8 @kind data */
extern s8 D_801490C7; /* @source 0x801490C7 @kind data */
extern u8 D_801F4130[]; /* @source 0x801F4130 @kind data */
extern u8 D_801F4131[]; /* @source 0x801F4131 @kind data */

/* @source 0x801F2C04
 * @behavior Stores 0xFFFF to status D_801490A8, then copies bytes from row arrays D_801F4130/D_801F4131 at index D_801490C7*2 into work fields 0x18/0x1C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFromGateRow(void)
{
    u8 *work = D_80148208;
    D_801490A8 = 0xFFFF;
    FIELD_REF(s32, work, 0x18) = D_801F4130[D_801490C7 * 2];
    FIELD_REF(s32, work, 0x1C) = D_801F4131[PSX_REF(s8, 0x801490C7u) * 2];
}
