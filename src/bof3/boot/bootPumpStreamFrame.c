#include "bof3/boot/logo_internal.h"

#include <libpress.h>

/*
 * @source 0x801CEA98
 * @behavior pumps one frame of the CAPCOM30.STR MDEC stream. It waits up to a
 * 0x100000-iteration timeout for func_801D2558 to publish the VLC bitstream and
 * frame-header pointers and reports 1 on timeout; then records the new frame
 * number in currentStreamFrame and the previous one in previousStreamFrame, resets the LOGO
 * frame column RECT streamColumnRect to x 0, the y offset of the buffer selected by
 * streamDisplayIndex, 0x18 wide and 0xF0 high, resets the DCT decoder, submits the CD
 * work buffer of the current streamVlcBufferIndex index, decodes the bitstream into the
 * buffer selected by the toggled index, advances the decoder stream position,
 * advances the frame column through waitStreamTransfer when the previous frame
 * number left the 0xAD..0xFE window, then waits two vsyncs, flips the display
 * buffer and returns whether the previous frame number reached 0xDC.
 * @status exact
 * @match 100.00
 * @residual none
 * live comparison is instruction- and byte-exact.
 */
s32 bootPumpStreamFrame(void) {
  u_long* data;
  u_long* header;
  u_long new_frame;
  u_long last_frame;
  u_long timeout;
  u_long index;
  s32 y;
  s32 finished;

  y = -(streamDisplayIndex != 0) & 0xF0;
  timeout = 0x100000;
  while (func_801D2558(&data, &header) != 0) {
    if (--timeout == 0) {
      return 1;
    }
  }
  last_frame = currentStreamFrame;
  previousStreamFrame = last_frame;
  new_frame = header[2];
  finished = (last_frame >= 0xDC);
  streamColumnRect.x = 0;
  streamColumnRect.y = y;
  streamColumnRect.w = 0x18;
  streamColumnRect.h = 0xF0;
  currentStreamFrame = new_frame;
  DecDCTReset(1);
  DecDCTin(STREAM_VLC_BUFFERS(streamVlcBufferBase)[streamVlcBufferIndex], 1);
  func_801D6FCC(streamColumnBuffer, 0xB40);
  index = (streamVlcBufferIndex < 1);
  streamVlcBufferIndex = index;
  DecDCTvlc(data, STREAM_VLC_BUFFERS(streamVlcBufferBase)[index]);
  func_801D2464(data);
  if ((previousStreamFrame - 0xAD) >= 0x52) {
    waitStreamTransfer();
  }
  VSync(2);
  flipStreamBuffer();
  return finished;
}
