#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CEC88
 * @behavior waits for the LOGO.EXE stream transfer flag streamTransferPending to clear,
 * spinning on the flag that the startStreamDecoder stream setup arms and the
 * func_801CECA4 MDEC output callback completes.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
void waitStreamTransfer(void) {
  do {
  } while (streamTransferPending != 0);
}
