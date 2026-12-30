#include "bof3/bof3.h"
#include "bof3/plchar/countdown_projected_cell_claim.h"

extern u8* D_1F800044; /* @source 0x1F800044 @kind unknown */
extern s32 routeOffsetXTable[]; /* @source 0x80181B94 @kind table */
extern s32 routeOffsetYTable[]; /* @source 0x80181B98 @kind table */
extern u8 workRecordAnimationTable[]; /* @source 0x801468FC @kind unknown */

extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */
u8 claimMapCellRecord(s16 x, s16 y); /* @source 0x801CED1C */
u8 stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* @source 0x801CEA94
 * @behavior Decrements work byte 0x0A and always polls stepActiveWorkSequence
 *           before returning. Only on expiry, projects the position at 0x34
 *           and 0x38 using twice the offsets selected by route byte 0x08,
 *           sets animation bit 0 for a slot found at range zero, attempts
 *           to claim the projected cell, then increments step byte 0x02.
 *           After a failed claim, tries the next X cell if X is fractional,
 *           then the next Y cell if still unclaimed and Y is fractional.
 * @status exact
 * @match 100.00
 * @residual none
 */
PLCHAR_DEFINE_COUNTDOWN_PROJECTED_CELL_CLAIM(
    markAnimationBitExpires,
    D_1F800044, routeOffsetXTable, routeOffsetYTable, workRecordAnimationTable,
    findProjectedWorkSlot,
    claimMapCellRecord,
    stepActiveWorkSequence)
