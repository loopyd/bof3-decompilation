#include "bof3/core/slus_internal.h"

extern int rand(void);

/* @behavior Initializes the game runtime, then runs the permanent frame loop,
 * including the guarded EMI service/reset path.
 * @source 0x8014AAC8
 * @status exact
 * @match 100.00
 * @residual none
 */
void bootMainLoop(void) {
  u8* work;

  noopHandler2();
  D_8018B300 = 0;
  initBootRuntime();
  runLogoExe();
  DrawSyncCallback(captureBootVsync);
  installCallbackSlot(0, initMainLookupState);

  for (;;) {
    VSync(2);
    rand();
    PutDispEnv((DISPENV*)activeBootBufferState);
    PutDrawEnv((DRAWENV*)(activeBootBufferState + 0x14));
    uploadPendingVramImage();
    flushPendingBankImages();
    DrawOTag((u_long*)(activeBootBufferState + 0x8c));
    pollPadPressedEdges();
    pollSpuVoiceKeys();

    framePageIndexState ^= 1;
    work = bootWorkBufferTable + framePageIndexState * 0x90;
    activeBootBufferState = work;
    ClearOTagR((u_long*)(work + 0x70), 8);
    rebuildBootRenderTables();

    if ((D_80145AA4 & 0x900) == 0x900) {
      if (resetHoldCounterState == 60) {
        if (isEmiLoaderReady() != 0) {
          resetHoldCounterState = 0;
          shutdownAudioRuntime();
          dispatchCallbackSlots();
          installCallbackSlot(0, initMainLookupState);
        }
      } else {
        resetHoldCounterState++;
      }
    } else {
      resetHoldCounterState = 0;
    }

    tickCallbackSlotScheduler();
    tickXaServiceMode();
    bootLoopVsyncState = VSync(1);
    DrawSync(0);
    linkRenderOtPackets();
    D_80143E6C++;
  }
}
