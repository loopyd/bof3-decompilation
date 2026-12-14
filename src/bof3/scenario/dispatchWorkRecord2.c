#include "bof3/bof3.h"

typedef void (*Scena19RecordCallback)(u8* record, u32 arg1);

extern Scena19RecordCallback D_801F6DE0[];
extern u32 D_8014686C;

/* @source 0x801F6D10
 * @behavior Uses the unsigned index at record offset 0x7A to select a
 * callback from 0x801F6DE0. The three pointers there also occupy slots 4
 * through 6 of the table at 0x801F6DD0. The callback receives the record
 * and the value at 0x8014686C. The dispatcher restores $ra and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkRecord(u8* record) {
  D_801F6DE0[record[0x7A]](record, D_8014686C);
}
