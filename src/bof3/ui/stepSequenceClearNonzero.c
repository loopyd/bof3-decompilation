#include "bof3/ui/game00_internal.h"

/*
 * @behavior Steps the scratch work sequence through stepActiveWorkSequence and clears
 * publishedWorkRecordState[0x12B] when its low return byte is nonzero. A nonzero result can
 * mean sequence end or a control redirect. The scratch work pointer and
 * publishedWorkRecordState need not identify the same record.
 * @source 0x801B2D54
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepSequenceClearNonzero(void)
{
    if (stepActiveWorkSequence() != 0u) {
        publishedWorkRecordState[0x12B] = 0;
    }
}
