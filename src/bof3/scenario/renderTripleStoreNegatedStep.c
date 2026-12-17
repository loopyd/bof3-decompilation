#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern s32 D_801FE738; /* @source 0x801FE738 @kind data */
extern s32 D_801FE73C; /* @source 0x801FE73C @kind data */
extern s32 D_801FE740; /* @source 0x801FE740 @kind data */

void func_801AFE18(void* arg0);
void func_801F9020(void* arg0, void* arg1);
void func_801F92F0(void* arg0, void* arg1);

/* @source 0x801F8C78
 * @behavior Per-frame work-state handler 22 of the overlay's 27-entry handler
 * table at 0x801FE57C: it fills a 0x20-byte projection scratch through
 * func_801AFE18, calls func_801F9020 and then func_801F92F0 with the work
 * pointers at 0x34 and 0x0C, stores the negated work words at 0x0C, 0x10 and
 * 0x14 into the payload data words D_801FE738, D_801FE73C and D_801FE740,
 * arms the work countdown byte at offset 9 with 0x80 and increments the work
 * state byte at offset 1. It takes no arguments, returns nothing and its
 * 0x38-byte frame keeps $ra across the calls plus the 0x20-byte scratch.
 *
 * Evidence: the handler address is word 22 (0x801FE5D4) of the overlay work
 * state handler table at 0x801FE57C; the scratch buffer and the two pointer
 * arguments match the exact sibling advanceWorkTripleRender (0x801F8BC4), and
 * func_801F92F0 (0x801F92F0) seeds its primitive at g_PrimCursor through
 * func_8017A9A4. The three negated work words are stored into the payload's
 * own data tail at 0x801FE738-0x801FE740 as plain local externs.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8C78 is one declared row ending at the next
 * declared entry 0x801F8D30; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTripleStoreNegatedStep(void) {
  u8 scratch[0x20];
  u8* work;

  func_801AFE18(scratch);
  func_801F9020(scratchpadWorkPointer + 0x34,
                scratchpadWorkPointer + 0x0C);
  func_801F92F0(scratchpadWorkPointer + 0x34,
                scratchpadWorkPointer + 0x0C);
  work = scratchpadWorkPointer;
  D_801FE738 = -*(s32*)(work + 0x0C);
  D_801FE73C = -*(s32*)(work + 0x10);
  D_801FE740 = -*(s32*)(work + 0x14);
  work[9] = 0x80;
  scratchpadWorkPointer[1]++;
}
