#include "bof3/context.h"
#include "bof3/core/slus_internal.h"

extern s32 cardIoEventState;
extern s32 cardTimeoutEventState;
extern s32 swNewEventState;
extern s32 swErrorEventState;
extern s32 hwIoeEventState;
extern s32 hwTimeoutEventState;
extern s32 hwErrorEventState;

/* @behavior opens and enables the boot-side event set used after the logo path
 * hands back to the disc/runtime layer.
 * @source 0x8014B1A4
 * @status exact
 * @match 100.00
 * @residual none
 */
void openBootEventSet(void) {
  EnterCriticalSection();
  cardIoEventState = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
  cardTimeoutEventState = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
  swNewEventState = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
  swErrorEventState = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
  hwIoeEventState = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, NULL);
  hwTimeoutEventState = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
  hwErrorEventState = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, NULL);
  ExitCriticalSection();
  EnableEvent(cardIoEventState);
  EnableEvent(cardTimeoutEventState);
  EnableEvent(swNewEventState);
  EnableEvent(swErrorEventState);
  EnableEvent(hwIoeEventState);
  EnableEvent(hwTimeoutEventState);
  EnableEvent(hwErrorEventState);
  InitCARD(1);
  func_8017E07C();
  _bu_init();
  ChangeClearPAD(0);
}
