#include "bof3/boot/logo_internal.h"

#include <libpress.h>

/*
 * @source 0x801CE930
 * @behavior starts the CAPCOM30.STR stream after bootInitSubsystems
 * has published the work-area buffers: clears the streamVlcBufferIndex buffer index, the
 * streamTransferPending transfer flag and the previousStreamFrame frame number, resets the DCT
 * decoder, installs streamDecodeCallback as the MDEC output callback, arms the CD
 * stream for streamRingBuffer through func_801CFC00, sets the streamFilterFile and
 * streamFilterChannel filter bytes, converts the supplied LBA into the three BCD
 * minute/second/sector position bytes that func_801D0320 writes at
 * streamDiscPosition, and then repeats the three readiness probes (func_801CFEF4 for
 * modes 0xD and 2 on streamFilterFile/streamDiscPosition and func_801D2180 for one
 * 0x1C8-byte frame) while any probe has reported not-ready; it then waits for
 * func_801D2558 to publish the VLC bitstream and frame-header pointers, records
 * the frame number of the header in currentStreamFrame, decodes the bitstream into the
 * CD buffer of the current index through DecDCTvlc, advances the decoder stream
 * position through func_801D2464 and always returns 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 startStreamDecoder(u_long disc_lba) {
  u_long* data;
  u_long* header;
  s32 pending;
  u_long size;

  streamVlcBufferIndex = 0;
  streamTransferPending = 0;
  previousStreamFrame = 0;
  DecDCTReset(0);
  do {
    size = 0x1C8;
  } while (0);
  DecDCToutCallback(streamDecodeCallback);
  func_801CFC00(streamRingBuffer, 0xF);
  pending = 0;
  func_801D23DC(1, 1, 0xFFFFFFF, 0, 0);
  streamFilterFile = 1;
  streamFilterChannel = 1;
  func_801D0320(disc_lba, &streamDiscPosition);
  do {
    if (func_801CFEF4(0xD, &streamFilterFile, 0) == 0) {
      pending++;
    }
    if (func_801CFEF4(2, &streamDiscPosition, 0) == 0) {
      pending++;
    }
    if (func_801D2180(size) == 0) {
      pending++;
    }
  } while (pending != 0);
  do {
  } while (func_801D2558(&data, &header) != 0);
  currentStreamFrame = header[2];
  DecDCTvlc(data, STREAM_VLC_BUFFERS(streamVlcBufferBase)[streamVlcBufferIndex]);
  func_801D2464(data);
  return 0;
}
