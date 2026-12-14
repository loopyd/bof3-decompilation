#include "bof3/bof3.h"

typedef void (*BmagicMagic15103Handler)(void);

void dispatchWorkPhase(void);
void dispatchRecordSelect(void);

/* @source 0x801EEDE0
 * @behavior Reads the scratchpad work pointer at 0x1F800044 and uses the
 * work object's unsigned byte at offset 2 to select a handler from a local
 * two-entry array: 0x801EEE38 followed by 0x801EF318. Invokes the selected
 * handler without arguments. The original does not check the index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callLocalPair(void) {
  BmagicMagic15103Handler handlers[2] = {
      dispatchWorkPhase, dispatchRecordSelect };

  handlers[SPAD_PTR_SLOT(u8, 0x44u)[2]]();
}
