#include "bof3/ui/game00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* File-local prototype: the target header deliberately does not declare this
 * shared main-executable service (see the note there - its callers disagree on
 * the signature, and a header declaration collides with
 * src/bof3/ui/stateActiveGameRecords.c's struct GameWorkArea* prototype). */
void func_8014D290(void);

/*
 * @source 0x8019C910
 * @behavior Runs the shared readiness helper stepActiveWorkSequence and, when it reports
 * ready (non-zero byte), clears the scratchpad work-area flags through
 * stateClearWorkHead; while the helper is not ready the shared main-executable
 * service func_8014D290 runs instead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateWorkFlagsReady(void)
{
  if (stepActiveWorkSequence() != 0u) {
    stateClearWorkHead();
  } else {
    func_8014D290();
  }
}
