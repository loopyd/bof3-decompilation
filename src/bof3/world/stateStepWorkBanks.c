#include "bof3/bof3.h"

/* Scratchpad pointer cell that publishes the overlay work record. Declared
 * plain, not volatile: the body re-reads the cell after the request call and
 * again after the two bank sweeps, and each byte store in between may alias
 * the cell itself, so the compiler re-materialises the cell address and
 * reloads the pointer at those two points. The same binding and the same
 * reload shape measured exact in this target's init handler at 0x801F2C48. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared main-RAM byte this body raises to 1 on its first frame. No reviewed
 * record of this target or of the shared map names the role of the cell, so
 * the binding keeps the raw address placeholder. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* @source 0x8015507C */
void activateCellPrimitives(s32 arg0, s32 arg1);
void func_801AFE18(void* arg0);
s32 stepWorkTableCountdowns(void);
s32 stepVelocityBounceCountdowns(void);

/* @source 0x801F2DA4
 * @behavior Overlay step handler of the state-byte-1 handler run at
 *   0x801F431C: the run word at 0x801F4320 holds this address, entry 1 of a
 *   run whose dispatcher is at 0x801F2C04 and whose entry 0 at 0x801F2C48
 *   stores 1 in the work record byte at +0x01 so its own run reaches this
 *   body. On a frame where the record byte at +0x02 of the pointer published
 *   at the scratchpad cell 0x1F800044 is zero it stores 1 in the shared byte
 *   0x8014933B, calls the shared request helper activateCellPrimitives with 2 and
 *   0x77, re-reads the pointer cell and increments that +0x02 byte. Every
 *   frame it then runs the shared projection setup func_801AFE18 on a
 *   0x20-byte stack scratch area at sp+0x10, calls the 0x28-byte-stride work
 *   table sweep stepWorkTableCountdowns (0x801F2FC4) and the 0x24-byte-stride
 *   effect table sweep stepVelocityBounceCountdowns (0x801F3368), and when
 *   the low byte of both results is zero it re-reads the pointer cell and
 *   increments the record byte at +0x01, which moves the run to its entry 2
 *   at 0x801F2E54 (callWorkReset). It takes no arguments, returns nothing and
 *   its 0x38-byte frame holds the scratch area with the saved s0 and ra above
 *   it.
 *
 * Name evidence: the only payload word naming 0x801F2DA4 is the second word
 *   of the handler run at 0x801F431C (payload offset 0x1720), and the
 *   dispatcher at 0x801F2C04 indexes that run with the work record byte at
 *   +0x01. The reviewed init handler at 0x801F2C48 records that it raises that
 *   byte from 0 to 1 so its own run advances to entry 1 at 0x801F2DA4, and
 *   this body raises the same byte to 2 when both sweeps report no live entry,
 *   which is entry 2 of the same run at 0x801F4324 (0x801F2E54, callWorkReset).
 *   The two sweeps it steps are this target's own reviewed work-table actions:
 *   0x800E4800 is the work table the reviewed init helper
 *   clearWorkTableEntries empties in 0x80 entries of 0x28-byte stride, and
 *   0x800E5C00 is the table stepVelocityBounceCountdowns sweeps. The name
 *   therefore pairs the state handler role of the byte-1 run with the two
 *   banks it steps; the meaning of the shared byte 0x8014933B and of the
 *   2/0x77 request pair is not established by any reviewed record, so the
 *   prose keeps those numbers.
 *
 * Shape evidence: a payload scan over all 398 extracted binaries under
 *   out/binaries found this 176-byte body once, at file offset 0x1A4 of this
 *   target, so no byte-identical sibling exists and the clone lever is
 *   declined. A second pass that compares the opcode and register fields of
 *   every instruction against every payload found no other member within four
 *   words, so no sibling supplied a statement order and the body was written
 *   directly from the original bytes of this span.
 *
 *   Probes kept the losing spelling: holding the pointer cell in the one
 *   named local from the leading test (`work = D_1F800044; if (work[2] == 0)`)
 *   measured 41/44 instructions with the first difference at offset 0, the
 *   pointer temporary in $v1 where the original uses $v0. Reading the cell
 *   inline at that test (`if (D_1F800044[2] == 0)`) while keeping the named
 *   local for the two later reloads measured 44/44 exact; reading the cell
 *   inline at all three sites, and using one local per reload, each measured
 *   the same 44/44.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStepWorkBanks(
    void) {
  u8 scratch[0x20];
  u8* work;
  s32 handled;
  s32 active;

  if (D_1F800044[2] == 0) {
    overlayDrawMode = 1;
    activateCellPrimitives(2, 0x77);
    work = D_1F800044;
    work[2] = work[2] + 1;
  }
  func_801AFE18(scratch);
  handled = stepWorkTableCountdowns();
  active = stepVelocityBounceCountdowns();
  if ((handled & 0xFF) == 0 && (active & 0xFF) == 0) {
    work = D_1F800044;
    work[1] = work[1] + 1;
  }
}
