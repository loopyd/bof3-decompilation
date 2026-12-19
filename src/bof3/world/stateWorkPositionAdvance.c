#include "bof3/bof3.h"

extern u8 D_80146867; /* @source 0x80146867 @kind data */
extern u8 *workCounterRecordState; /* @source 0x80148210 @kind data */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* @source 0x801F3980 */
extern u8 projectCueCellsProgress(s32 *x, s32 *y);
/* @source 0x801F3BA0 */
extern void retreatWorkCellColumn(s32 x, s32 y);
/* @source 0x801F3A14 */
extern void advanceWorkCellColumn(s32 x, s32 y);

/* @source 0x801F37A8
 * @behavior Obtains two work-position words through 0x801F3980. When its
 *           byte result is nonzero, mode 10 calls 0x801F3BA0 and advances
 *           the shared record halfword at +0x0A by 6 unless work word +0x34
 *           is 0x688000. Mode 20 calls 0x801F3A14, then advances that
 *           halfword by 3 and writes 0x2D to 0x801448EC if the reloaded
 *           work word +0x34 is 0x858000. Other modes do nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateWorkPositionAdvance(void) {
  s32 x;
  s32 y;

  if (projectCueCellsProgress(&x, &y)) {
    if (D_80146867 == 10) {
      if (SPAD_PTR_SLOT(s32, 0x44u)[0xD] != 0x688000) {
        retreatWorkCellColumn(x, y);
        FIELD_REF(u16, workCounterRecordState, 0x0A) += 6;
      }
    } else if (D_80146867 == 20) {
      advanceWorkCellColumn(x, y);
      if (SPAD_PTR_SLOT(s32, 0x44u)[0xD] == 0x858000) {
        FIELD_REF(u16, workCounterRecordState, 0x0A) += 3;
        fairyProgress = 0x2D;
      }
    }
  }
}
