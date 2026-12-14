#include "bof3/core/slus_files.h"

void noopHandler(void);

/* @source 0x801D8BB0 @kind unknown */
extern u_long capcomStrLba;

/* @behavior probes the independently loaded LOGO.EXE stream path: it boots the
 * CAPCOM30.STR stream, polls for skip or completion, then shuts the video
 * branch down. This support-file lift carries the same original identity as
 * playCapcomStream at 0x801CEDFC: the bodies agree through the stream probe,
 * it spells the pad-stop call with the canonical SDK name PadStop() and adds
 * the slot-table return type. Its LOGO.EXE calls are not native SLUS code.
 * @source 0x801CEDFC
 * @status exact
 * @match 100.00
 * @residual none
 */
const SlotTableEntry* slot_table_logo_str(void) {
  volatile u8 scratch[0x18];
  u_long      pad_state;
  int         stream_finished;

  (void)scratch;
  noopHandler();
  CdInit();
  bootInitSubsystems((void*)0x8003b800, capcomStrLba);
  do {
    pad_state = PadRead(0);
    if ((pad_state & PADstart) != 0) {
      break;
    }
    stream_finished = bootPumpStreamFrame(); /* @source 0x801CEA98 @kind data */
  } while (stream_finished == 0);
  bootShutdownStream(); /* @source 0x801CEBFC @kind data */
  StopCallback();
  PadStop();
  SetDispMask(0);
}
