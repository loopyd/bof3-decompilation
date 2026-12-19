#include "bof3/bof3.h"

typedef void (*Boss01816Handler)(void);

/* Overlay entrypoints this installer publishes. The first two are void
 * routines; the third is the overlay's mode dispatcher, which reads a byte
 * index in $a0, so it is stored through the void slot type. */
void selectMode35Branch(void);
void setupOwner1Bands(void);
s32 raiseModeFlags2(u8 mode);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss01816Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss01816Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss01816Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C23F8
 * @behavior Publishes this overlay's second handler trio into the shared hook
 * slots: selectMode35Branch (progress switch: reads the battleStateFlags bit 0x2, selects
 * progress 0x1A/0x23 from the battlePhaseFlagState bit 0x2 or 0x1C/0x3A from
 * testSharedFlagBit probes, stores it to D_80146875 and copies four halfwords into
 * D_801FD6FC..D_801FD702) into 0x801463A4, setupOwner1Bands (setup hook: starts the
 * 0x801EB630 band for owner 1 through func_800AC870 only while the 0x4000 bit of
 * the presence halfword 0x801EB6B2 is clear, then the 0x801EB748 and 0x801EB860
 * bands for owners 3 and 4, settling each owner record with func_800AC844)
 * into 0x801463A8, and the mode dispatcher raiseModeFlags2 (six-entry jump table
 * at 0x800C181C) into 0x801463AC; the dispatcher's index argument is dropped by
 * the void slot type. Same trio shape as the sibling installers 0x800C2114 and
 * 0x800C26DC of this overlay, which write the same three slots in the same
 * order. No in-payload caller: the main program reaches it through its overlay
 * entry point.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooks24(void) {
  battleFrontHookState = selectMode35Branch;
  battleFrontendHookState = setupOwner1Bands;
  D_801463AC = (Boss01816Handler)raiseModeFlags2;
}
