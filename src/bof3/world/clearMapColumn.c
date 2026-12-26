#include "bof3/bof3.h"

/* Shared world-marker queue: the sibling world targets declare the same
 * prototype (it is absent from the shipped headers), and this payload's
 * generated undefined_funcs_auto.txt row binds the address, so the name keeps
 * the raw spelling.
 * @source 0x801A4BC0 @kind function */
extern void func_801A4BC0(s16 x, s16 y, u32 size);

/* @source 0x801F2C04
 * @behavior Queues three shared world-marker elements through func_801A4BC0 at
 *           (0xC, 0x1E), then (0xC, 0x1C) and (0xC, 0x1D), each with size 0.
 *           Takes no arguments and returns nothing, and its 0x18-byte frame
 *           only keeps $ra across the three calls.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Naming evidence: the target already binds this address as clearMapColumn
 * (config/targets/emi/world01/area038/13/symbols.txt and the generated
 * WEAK_SYMBOL_AT row), the Splat subsegment carries the same name, and the
 * spelling satisfies the name schema: three lowercase-initial camelCase tokens
 * led by the functional category clear. The body queues one column of three
 * cells at x = 0xC covering y = 0x1C to 0x1E through the shared marker queue,
 * emitted 0x1E-first, the same coordinates the sibling queueElementBlockSize
 * at 0x801F2C4C carries with size 0xC0.
 *
 * Shape evidence: the body has its own prologue, its three calls and its own
 * jr $ra, so it is code rather than data. It is instruction for instruction
 * the stream of the exact sibling queueElementBlockSize at 0x801F2C4C,
 * differing only in the three a2 immediates (0 here, 0xC0 there), so the shape
 * is fixed by that pair while this function writes its own size-0 literals;
 * each size-0 immediate emits as move $a2, $zero in the call's delay slot.
 */
void clearMapColumn(
    void) {
  func_801A4BC0(0xc, 0x1e, 0);
  func_801A4BC0(0xc, 0x1c, 0);
  func_801A4BC0(0xc, 0x1d, 0);
}