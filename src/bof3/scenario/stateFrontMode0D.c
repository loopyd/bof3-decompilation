#include "bof3/bof3.h"

/* @source 0x80143C40 @kind data */
extern u16 frontModeGateState;
/* @source 0x80143F1F @kind data */
extern u8 D_80143F1F;
/* @source 0x80146258 @kind data */
extern u16 D_80146258;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;

void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void func_8015D554(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
void func_801636A0(u32 arg0, u32 arg1);
s32 func_80163EA0(void);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
    u8 context_kind);

/* @source 0x801F8CAC
 * @behavior Overlay primary-state handler reached only indirectly (through the
 * overlay's primary-state handler table): it switches on the shared sub-state
 * byte D_80146875 over eight values through the overlay-local jump table at
 * 0x801F6D24 (payload offset 0x124), where value 7 is an explicit empty case
 * that falls to the shared epilogue, which is what the original's eight-word
 * table and its eighth entry at the epilogue address encode; a seven-case
 * switch without it emits a seven-word table and a bound of 7.
 * Sub-state 0 advances the sub-state to 1, sets bit 0x0B of the shared flag
 * word D_8014686C, sets bit 3 of the shared mode halfword D_80146258 and sets
 * front-end mode 0xD through setFrontLocalMode. Sub-state 1, once the shared gate
 * halfword frontModeGateState reads zero, clears the shared effect-bank byte
 * D_8014832E, runs the shared field-record reinitializer func_801C16B8,
 * advances to 2 and runs func_8015D554(0, 0, 4, 0x1E). Sub-state 2 runs
 * func_801636A0(0, 1) and advances to 3. Sub-state 3 advances to 4 while the
 * low byte func_80163EA0 answers is non-zero. Sub-state 4 advances to 5,
 * requests the shared selector context bundle
 * resolveFrontSelection(0x31, 0x440000, 0x210000, 0x80) and runs
 * activateFrontendSelection(0x10, 0x64, 8). Sub-state 5 advances to 6 and arms the shared
 * effect-bank byte D_8014832E with 0x1F. Sub-state 6, once g_ScenarioProgress
 * reads 0x28, advances to 7, sets bits 0x0C, 0x0E and 0x0F and clears bit 0x3F
 * of the shared flag word D_8014686C, toggles bit 3 of the shared mode halfword
 * D_80146258, requests the shared selector context bundle
 * resolveFrontSelection(0x45, 0x1E0000, 0x190000, 0x80) and stores 0xFF in the shared
 * cue byte D_80143F1F. It takes no arguments and returns nothing; the 0x18-byte
 * frame only keeps $ra across the calls, and every case ends with a jump to the
 * shared epilogue except the final one. Its 516 bytes were written from the
 * `switch (D_80146875)` jump-table spelling of the exact sibling
 * audioStartAction23Phase (0x801F96E0) and the flag-bit, mode-halfword and
 * context-request statement shapes of the exact siblings stateRouteEntryChain
 * (0x801FB204) and stateRequestContext4E (0x801F9148), with this span's own
 * case set, flag indices, settings and context bundles read from its bytes. The
 * name records the evidenced front-end mode 0xD that sub-state 0 sets through
 * setFrontLocalMode and that opens the eight-sub-state sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFrontMode0D(void) {
  switch (D_80146875) {
  case 0:
    D_80146875 = 1;
    setSharedFlagBit(D_8014686C, 0xB);
    D_80146258 |= 8;
    setFrontLocalMode(0xD);
    break;
  case 1:
    if (frontModeGateState != 0) {
      break;
    }
    D_8014832E = 0;
    func_801C16B8();
    D_80146875 = 2;
    func_8015D554(0, 0, 4, 0x1E);
    break;
  case 2:
    func_801636A0(0, 1);
    D_80146875 = 3;
    break;
  case 3:
    if ((func_80163EA0() & 0xFF) != 0) {
      D_80146875 = 4;
    }
    break;
  case 4:
    D_80146875 = 5;
    resolveFrontSelection(0x31, 0x440000, 0x210000, 0x80);
    activateFrontendSelection(0x10, 0x64, 8);
    break;
  case 5:
    D_80146875 = 6;
    D_8014832E = 0x1F;
    break;
  case 6:
    if (g_ScenarioProgress == 0x28) {
      D_80146875 = 7;
      setSharedFlagBit(D_8014686C, 0xC);
      setSharedFlagBit(D_8014686C, 0xE);
      setSharedFlagBit(D_8014686C, 0xF);
      clearSharedFlagBit(D_8014686C, 0x3F);
      D_80146258 ^= 8;
      resolveFrontSelection(0x45, 0x1E0000, 0x190000, 0x80);
      D_80143F1F = 0xFF;
    }
    break;
  case 7:
    break;
  }
}
