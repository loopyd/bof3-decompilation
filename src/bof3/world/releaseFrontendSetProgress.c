#include "bof3/bof3.h"

/* @source 0x8015C058 @kind function */
extern void releaseFrontendOverlay(void);
/* @source 0x801BE1B0 @kind function */
extern void func_801BE1B0(u32 step);
/* @source 0x8015B580 @kind function */
extern void setSharedFlagBit(void* block, u8 bit_index);
/* @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                         u8 context_kind);
/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x801448EB @kind data */
extern u8 uiMode;
/* @source 0x801448EC @kind data */
extern s8 fairyProgress;

/* @source 0x801F30BC
 * @behavior Dispatches on signed progress byte 0x801448EC. For progress 0,
 *           waits until phase byte 0x80143BB0 is not 2, releases the shared
 *           front end, requests step 6 and sets bit 0x88 in block 0x80144F28.
 *           For progress 0xA, applies the same phase guard and release,
 *           sets bit 0x89 and requests selector context (0x79, 0x2A0000,
 *           0x1A0000, 7). Both handled paths clear state-entry byte
 *           0x801448EB and progress. Other progress values do nothing.
 *           Takes no arguments and returns nothing.
 *
 * Name evidence: the original switch, helper calls, constants and byte
 * stores establish the two flag-setting release paths. Same-target sources
 * identify the state-entry and progress cells; area027 declarations identify
 * the shared release, step, bit-set and selector-context helper interfaces.
 * The block argument stays relative to the progress pointer, as the original
 * adds 0x63C to its saved base. No payload call or pointer names this entry,
 * so its loader-facing interface remains structural.
 * @status exact
 * @match 100.00
 * @residual none
 */
void releaseFrontendSetProgress(void) {
  s8* progress = &fairyProgress;

  switch (*progress) {
    case 0:
      if (D_80143BB0 == 2) {
        return;
      }
      releaseFrontendOverlay();
      func_801BE1B0(6);
      setSharedFlagBit(progress + 0x63C, 0x88);
      break;
    case 0xA:
      if (D_80143BB0 == 2) {
        return;
      }
      releaseFrontendOverlay();
      setSharedFlagBit(progress + 0x63C, 0x89);
      resolveFrontSelection(0x79, 0x2A0000, 0x1A0000, 7);
      break;
    default:
      return;
  }
  uiMode = 0;
  *progress = 0;
}
