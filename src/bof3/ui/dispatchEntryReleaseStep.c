#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D32D4
 * @behavior dispatches the handler selected by handlerIndexState from the
 * entryReleaseStepTable table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchEntryReleaseStep(void) { entryReleaseStepTable[handlerIndexState](); }
