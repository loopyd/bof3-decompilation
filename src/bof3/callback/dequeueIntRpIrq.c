#include "bof3/context.h"
#include "bof3/core/slus_internal.h"

/* PsyQ LIBAPI dequeue of an interrupt registration point; absent from the
 * vendored libapi.h. */
extern void SysDeqIntRP(int pri, void* rp);

/* @behavior dequeues priority-1 interrupt registration point intRpDequeueState under
 * a critical section and returns 1.
 * @source 0x8017F27C
 * @status exact
 * @match 100.00
 * @residual none
 */
int dequeueIntRpIrq(void) {
  EnterCriticalSection();
  SysDeqIntRP(1, intRpDequeueState);
  ExitCriticalSection();
  return 1;
}
