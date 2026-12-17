#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void func_801AFE18(void* arg0);
void func_801F9020(void* arg0, void* arg1);

/* @source 0x801F8F4C
 * @behavior Per-frame work-state handler 25 of the overlay's 27-entry handler
 * table at 0x801FE57C: it subtracts the work object's words at 0x18, 0x1C and
 * 0x20 from its words at 0x0C, 0x10 and 0x14, calls the shared projection
 * scratch initializer func_801AFE18 on a 0x20-byte stack buffer, and passes the
 * work pointers at 0x34 and 0x0C to func_801F9020. It then decrements the
 * unsigned work countdown byte at offset 9 and, when that byte reaches zero,
 * increments the unsigned work state byte at offset 1. It takes no arguments,
 * returns nothing and its 0x38-byte frame keeps $ra across the calls plus the
 * 0x20-byte projection scratch.
 *
 * Evidence: the handler address is word 25 (0x801FE5DC) of the overlay work
 * state handler table at 0x801FE57C; its body is the exact mirror sibling of
 * the lifted advanceWorkTripleRender (0x801F8BC4), differing only in the
 * `subu` triplet in place of `addu`, so the statement order, operand forms,
 * address reloads and declaration style come from that sibling and the sign is
 * written from this span's own bytes. The shared projection scratch initializer
 * func_801AFE18 and the second helper func_801F9020 are the same two callees.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8F4C is one declared row ending at the next
 * declared entry 0x801F9000; the clone lever is ineligible because the
 * discriminating subtraction immediate direction makes no byte-identical twin.
 * @status exact
 * @match 100.00
 * @residual none
 */
void subtractWorkTripleRender(void) {
  u8 scratch[0x20];
  u8* work;

  work = scratchpadWorkPointer;
  *(s32*)(work + 0x0C) -= *(s32*)(work + 0x18);
  *(s32*)(work + 0x10) -= *(s32*)(work + 0x1C);
  *(s32*)(work + 0x14) -= *(s32*)(work + 0x20);
  func_801AFE18(scratch);
  func_801F9020(scratchpadWorkPointer + 0x34,
                scratchpadWorkPointer + 0x0C);
  if (--scratchpadWorkPointer[9] == 0) {
    scratchpadWorkPointer[1]++;
  }
}
