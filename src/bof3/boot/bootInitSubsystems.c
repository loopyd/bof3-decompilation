#include "bof3/boot/logo_internal.h"

/*
 * @source 0x801CE760
 * @behavior initializes LOGO.EXE work-area globals, then starts dependent
 * subsystems and the supplied disc-LBA setup.
 * @status exact
 * @match 100.00
 * @residual none
 * live audit is instruction- and byte-exact.
 */
void bootInitSubsystems(s32 work_base, u_long disc_lba) {
  u8 scratch[0x30];

  (void)scratch;
  streamRingBuffer = work_base + 0x2D00;
  streamColumnBuffer = work_base;
  streamInitClear = 0;
  streamVlcBufferBase = work_base + 0xA500;
  streamAlternateVlcBuffer = work_base + 0x10480;
  CdReadSync(0, 0);
  PadInit(0);
  setupStreamDisplay();
  startStreamDecoder(disc_lba);
  rampCdMixLevel();
}
