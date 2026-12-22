#include "bof3/core/slus_files.h"

void noopHandler(void);

/* @source 0x801D8BB0 @kind unknown */
extern u_long capcomStrLba;

/* @behavior probes the independently loaded LOGO.EXE stream path: it boots the
 * CAPCOM30.STR stream, polls for skip or completion, then shuts the video
 * branch down. This support-file lift is proposed to share the identity of
 * playCapcomStream at 0x801CEDFC by body match, not a proven exactness: the
 * bodies agree through the stream probe and both call PadStop via distinct
 * image-local addresses (LOGO 0x801CEEF4 vs SLUS 0x801746E0); original LOGO
 * startup jumps to playCapcomStream. This lift adds the slot-table return type;
 * its LOGO.EXE calls are not native SLUS code; SLUS is a support-only proposal over padding with unverified result and ABI and no native confirmation.
 * @source 0x801CEDFC
 * @status partial
 * @match unavailable
 * @residual proposed identity by body match with the sibling playCapcomStream lift; native size inference is unavailable at 0x801CEDFC because the normalized binary carries padding there, so the claim records a proposal rather than proven exactness; both call PadStop via distinct image-local addresses (LOGO 0x801CEEF4 versus SLUS 0x801746E0), the original LOGO startup jumps to playCapcomStream, and this support-only proposal over padding keeps unverified result and ABI.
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
