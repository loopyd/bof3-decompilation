#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CECA4
 * @behavior MDEC output callback of the CAPCOM30.STR stream: calls func_801D263C
 * and clears streamDecodePending if the word is set, hands the LOGO frame
 * column RECT streamColumnRect and the streamColumnBuffer work buffer to func_801D44D4,
 * advances the column by 0x18 and, while the column stays inside the 0x1E0
 * line, resubmits the 0xB40-byte buffer through func_801D6FCC and publishes the
 * streamTransferPending transfer flag that waitStreamTransfer waits on; the flag is cleared
 * instead once the column leaves the line.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
void streamDecodeCallback(void) {
  u16 column;

  if (streamDecodePending != 0) {
    func_801D263C();
    streamDecodePending = 0;
  }
  func_801D44D4(&streamColumnRect, streamColumnBuffer);
  /* The column counter is read as an unsigned halfword and re-signed for the
   * line bound, as the original does. */
  column = *(u16*)&streamColumnRect.x + 0x18;
  streamColumnRect.x = column;
  if ((s16)column < 0x1E0) {
    func_801D6FCC(streamColumnBuffer, 0xB40);
    streamTransferPending = 1;
  } else {
    streamTransferPending = 0;
  }
}
