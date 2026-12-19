#include "bof3/core/slus_internal.h"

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
    PutDispEnv((DISPENV*)D_80143E68);
    PutDrawEnv((DRAWENV*)(D_80143E68 + 0x14));
    uploadPendingVramImage();
    flushPendingBankImages();
    DrawOTag((u_long*)(D_80143E68 + 0x8c));
    pollPadPressedEdges();
    pollSpuVoiceKeys();

    D_80143D44 ^= 1;
    work = D_80143D48 + D_80143D44 * 0x90;
    D_80143E68 = work;
    ClearOTagR((u_long*)(work + 0x70), 8);
    rebuildBootRenderTables();

    if ((D_80145AA4 & 0x900) == 0x900) {
      if (D_80143F44 == 60) {
        if (isEmiLoaderReady() != 0) {
          D_80143F44 = 0;
          shutdownAudioRuntime();
          dispatchCallbackSlots();
          installCallbackSlot(0, initMainLookupState);
        }
      } else {
        D_80143F44++;
      }
    } else {
      D_80143F44 = 0;
    }

    tickCallbackSlotScheduler();
    tickXaServiceMode();
    D_80143EF8 = VSync(1);
    DrawSync(0);
    linkRenderOtPackets();
    D_80143E6C++;
  }
}
