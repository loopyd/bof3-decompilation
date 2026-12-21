#include "bof3/bof3.h"

/* Shared selection seed cell of the main executable, read as a halfword. */
/* @source 0x80143F00 @kind unknown */
extern u16 D_80143F00;
/* Shared front selector bundle filled elsewhere in the main executable: the
 * seed halfword and the two context words the selector request consumes. */
/* @source 0x80145048 @kind data */
extern u16 D_80145048;
/* @source 0x80145040 @kind data */
extern u32 D_80145040;
/* @source 0x80145044 @kind data */
extern u32 D_80145044;
/* Shared primary mode byte of the main executable; a value of 2 marks it busy. */
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* Shared state entry byte of the main executable; this body clears it. */
/* @source 0x801448EB @kind unknown */
extern u8 uiMode;
/* Signed shared sub-state byte of the main executable; this body gates on it
 * reading zero and clears it. */
/* @source 0x801448EC @kind unknown */
extern s8 fairyProgress;
/* Shared context words of the main executable the bundle is seeded from. */
/* @source 0x80145EC4 @kind unknown */
extern u32 sharedPositionXState;
/* @source 0x80145EC8 @kind unknown */
extern u32 sharedPositionYState;

/* Shared front selector/context setter at 0x8019FA28: seeds a front selector
 * context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
    u32 context_b, u8 context_kind);

/* Shared overlay release helper at 0x8015C058. */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* @source 0x801F5E1C
 * @behavior Guarded one-shot front selection request. It returns at once while
 *           the shared sub-state byte fairyProgress reads nonzero or while the
 *           shared primary mode byte D_80143BB0 reads 2. On the frame both
 *           gates are open it publishes the front selector bundle: the seed
 *           halfword D_80145048 takes the shared halfword D_80143F00, and the
 *           context words D_80145040 and D_80145044 take the shared words
 *           sharedPositionXState and sharedPositionYState. It then requests selection 0x62 with
 *           context 0x380000 and 0x2C0000 of kind 1 through 0x8019FA28, runs
 *           the shared overlay release helper 0x8015C058, and clears the state
 *           entry byte uiMode and the gating sub-state byte fairyProgress.
 *           It takes no arguments and writes no result the payload reads.
 *
 *           Naming evidence: the body seeds the same three-cell front selector
 *           bundle other targets request through 0x8019FA28 and clears the
 *           gating sub-state byte, so the request is one-shot per zero read of
 *           that byte. The address is also one entry of a cross-overlay
 *           pointer table at 0x801C8570 in emi/etc/game/00, which names the
 *           indirect entry point but no role.
 *
 *           Lever evidence: the 0xA0-byte span opens with a frame-creating
 *           prologue and closes with jr ra, and analysis data-candidates on
 *           this target lists only 0x801F5F58, so the data lever is declined.
 *           Its row starts at its own glabel and ends where the next declared
 *           boundary begins, so the carve lever is declined. An opcode-masked
 *           scan of all 398 payloads in out/binaries found only this target's
 *           own copy, so the clone lever is ineligible.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestFrontSelectionOnce(void) {
  s8* gate;

  gate = &fairyProgress;
  if (*gate != 0) {
    return;
  }
  if (D_80143BB0 == 2) {
    return;
  }
  D_80145040 = sharedPositionXState;
  D_80145044 = sharedPositionYState;
  D_80145048 = D_80143F00;
  resolveFrontSelection(0x62, 0x380000, 0x2C0000, 1);
  releaseFrontendOverlay();
  uiMode = 0;
  *gate = 0;
}
