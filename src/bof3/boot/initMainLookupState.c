#include "bof3/core/slus_internal.h"

extern void func_8014E284(void); /* @source 0x8014E284 */
extern void func_8014E3F4(void); /* @source 0x8014E3F4 */
extern void func_8014E528(void); /* @source 0x8014E528 */
extern void func_80158E50(void); /* @source 0x80158E50 */
extern void func_8015CD00(void); /* @source 0x8015CD00 */
extern void func_8015CE70(void); /* @source 0x8015CE70 */
extern void resetLayoutBank(u32 layout_bank); /* @source 0x80161808 @kind function */
extern void SsUtSetReverbDepth(short depth, short mode);
extern void SsSetRVol(short rvol, short cdvol);
extern void installCallbackSlot(int slot_index, GameCallbackEntry callback);
extern void exitCurrentCallbackThread(void);
extern s32 isEmiLoaderReady(void);
extern void initStreamSlot(u32 slot_id);

extern u8  D_80143D76; /* @source 0x80143D76 @kind unknown */
extern u8  D_80145024; /* @source 0x80145024 @kind unknown */
extern u8  D_8014832E; /* @source 0x8014832E @kind unknown */
extern u8  D_80143D77; /* @source 0x80143D77 @kind unknown */
extern u8  D_80143E06; /* @source 0x80143E06 @kind unknown */
extern u8  D_80143E07; /* @source 0x80143E07 @kind unknown */
extern u8  D_801448D8[]; /* @source 0x801448D8 @kind data */
extern u8  D_80144950; /* @source 0x80144950 @kind unknown */
extern u8  D_80144951; /* @source 0x80144951 @kind unknown */
extern u8  clutBank; /* @source 0x80144952 @kind unknown */
extern u8  spriteGridIndexState; /* @source 0x80144953 @kind data */
extern u8  D_80144954; /* @source 0x80144954 @kind unknown */
extern u8  commandStripGateState; /* @source 0x80144955 @kind data */
extern u8  D_80144956; /* @source 0x80144956 @kind unknown */
extern u8  paletteStageSerial; /* @source 0x80145988 @kind unknown */
extern u32 dispatchContextState; /* @source 0x801459F0 @kind data */
extern u32 tableMainLookupRecords; /* @source 0x801459F4 @kind data */
extern u16 markerLayerMaskTable[]; /* @source 0x80145AB4 @kind data */
extern u16 D_80146258; /* @source 0x80146258 @kind unknown */
extern u16 D_8014625A; /* @source 0x8014625A @kind unknown */
extern u8  orderTableIndexState; /* @source 0x8014933E @kind unknown */
extern u8  D_8014EC64; /* @source 0x8014EC64 @kind unknown */
extern u16 D_8017F56C[]; /* @source 0x8017F56C @kind data */

/* @behavior performs the one-shot startup sequence installed as callback slot
 * zero: initializes the render clear rect, yields once, calls the startup
 * services, initializes the EMI stream slot and waits until the loader is
 * ready, sets the audio reverb and volume levels, clears the live save block,
 * copies the nine marker halfwords, resets the shared audio/frontend flags and
 * boot/dispatch table pointers, initializes the remaining subsystems, bumps the
 * palette stage serial, installs the next callback slot and exits the current
 * callback thread.
 * @source 0x8014EA80
 * @status exact
 * @match 100.00
 * @residual none
 */
void initMainLookupState(void) {
  u32 i;
  u8* dst;
  u16* src16;
  u16* dst16;

  clearRenderRect(0, 0, 0x400, 0x200);
  yieldCallbackSlotScheduler(1);
  func_8015CD00();
  resetLayoutBank(0);
  initStreamSlot(0x261);
  while (isEmiLoaderReady() == 0) {
    yieldCallbackSlotScheduler(1);
  }
  SsUtSetReverbDepth(0x28, 0x28);
  SsSetRVol(0x28, 0x28);
  func_8015CE70();
  dst = D_801448D8;
  for (i = 0; i < 0x10B0; i++) {
    *dst = 0;
    dst++;
  }
  D_80145024 = 0xFF;
  D_80146258 = 0;
  D_8014625A = 0;
  D_80144950 = 1;
  D_80144951 = 0;
  clutBank = 0;
  spriteGridIndexState = 0;
  D_80144954 = 0;
  commandStripGateState = 0;
  D_80144956 = 0;
  i = 0;
  dst16 = markerLayerMaskTable;
  src16 = D_8017F56C;
  for (; i < 9; i++) {
    *dst16 = *src16;
    dst16++;
    src16++;
  }
  func_80158E50();
  func_8014E3F4();
  func_8014E528();
  D_8014832E = 0x1F;
  orderTableIndexState = 6;
  dispatchContextState = 0x800D3800;
  tableMainLookupRecords = 0x800E3804;
  D_80143E07 = 0;
  D_80143E06 = 0;
  fadeAuxChannelState[0] = 0;
  D_80143D77 = 0;
  D_80143D76 = 0;
  fadeChannelState[0] = 0;
  func_8014E284();
  paletteStageSerial++;
  installCallbackSlot(1, (GameCallbackEntry)&D_8014EC64);
  exitCurrentCallbackThread();
}
