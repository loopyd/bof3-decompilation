#include "bof3/bof3.h"

/* Published scratch work object: the original materialises this cell with a
 * lui 0x1F80 plus a load at displacement 0x44 before the frame is created, then
 * again for the render call's argument pair, once for the motion block and once
 * for each of the tail's byte accesses, so the cell is read through this
 * target's map name rather than the constant-address accessor, whose shared
 * base would stay live across the calls in a saved register and widen the
 * frame. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

void claimFreeWorkRecord(void);

/* Per-frame passes this overlay's progress handlers run, still anchored to
 * their addresses. 0x801F3E7C is the record pass over the 0x800E4800 table
 * that ticks and draws the active records; 0x801F44B4 is the 0x800E48C0-table
 * effect draw pass. */
void tickCentreRimRecords(void);
void drawEffectEntriesAdvance(void);

/* Overlay quad renderer of this area: it primes a semi-transparent four-vertex
 * primitive through the shared primitive cursor, takes the work record's
 * three-word triple at +0x18 as arg0 and the triple at +0x34 as arg1, and uses
 * the byte handed as arg2 as the channel mask colour it stores into the
 * primitive. */
void renderBeamBetweenPoints(void* arg0, void* arg1, u8 channels);

/* @source 0x801F36C4
 * @behavior Overlay progress step handler, entry 6 of the nine-word handler
 *           row at 0x801F4E04 that the dispatcher 0x801F32C0 indexes with work
 *           record byte 1. It reads the frame byte at +0x06 of the work record
 *           published at the scratchpad pointer cell 0x1F800044 and stores that
 *           byte plus one back, so the byte counts the frames this handler
 *           runs; whenever the pre-increment value has its low two bits clear -
 *           every fourth frame - it calls the work-record spawn 0x801F3DE0,
 *           which claims the first free entry of the 0x18-byte-stride record
 *           table at 0x800E4800 and seeds it from this work record. It then
 *           runs this overlay's two per-frame passes 0x801F3E7C and 0x801F44B4
 *           in that order, re-reads the work record through the cell and
 *           renders it through the overlay quad renderer 0x801F3ADC with the
 *           record triple at +0x18, the triple at +0x34 and the channel mask
 *           0x40. Next, through one word view of the work pointer, it subtracts
 *           0x800 from the word at +0x0C and 0x200 from the word at +0x10, adds
 *           each updated word into the word that follows its own triple - +0x0C
 *           into +0x18 and +0x10 into +0x1C - and subtracts 4 from the work
 *           byte at +0x03. Finally it decrements the countdown byte at +0x09
 *           and, on the frame that countdown reaches zero, reloads it with 0x10
 *           and advances the state byte at +0x01 by one, which hands the record
 *           to the next handler of this row. It takes no arguments, returns
 *           nothing and its 0x18-byte frame only holds $ra at 0x10 across the
 *           four calls.
 *
 *           Evidence: payload asm at 0x801F36C4 - lui 0x1F80 plus lw 0x44
 *           before the frame is created, addiu $sp,-0x18, sw $ra,0x10($sp), lbu
 *           $v1,0x6($v0), nop, addiu $a0,$v1,1, andi $v1,$v1,3, bnez to the join
 *           with sb $a0,0x6($v0) in its delay slot, jal 0x801F3DE0 only on the
 *           fall-through, then jal 0x801F3E7C and jal 0x801F44B4 with nop delay
 *           slots, a fresh lui/lw pair of the same cell into $a1 with addiu
 *           $a2,$zero,0x40 and addiu $a0,$a1,0x18, jal 0x801F3ADC with addiu
 *           $a1,$a1,0x34 in its delay slot, a third lui/lw pair whose base $v1
 *           stays live across the motion block: lw 0x10, lw 0x0C, addiu -0x200,
 *           sw 0x10, lw 0x18, addiu -0x800, sw 0x0C, lbu 0x3, lw 0x0C, addiu
 *           -0x4, sb 0x3, lw 0x1C, addu, sw 0x18, lw 0x10, addu, sw 0x1C, then a
 *           fourth lui/lw pair with lbu 0x9, addiu $v0,$v0,-1, sb $v0,0x9($a1)
 *           followed by andi $v0,$v0,0xFF and bnez to the epilogue, and on the
 *           expiry path a fifth lui/lw pair storing addiu $v0,$zero,0x10 at 0x9
 *           and a sixth reading, advancing and storing back the byte at 0x1,
 *           then lw $ra,0x10($sp), addiu $sp,$sp,0x18, jr $ra.
 *
 *           Shape evidence: the 0x108-byte span is word-identical to the exact
 *           sibling claimPassesIntegrateReload in emi/world02/area098/13 at
 *           0x801F3BD4 except its four own-payload jal immediates (targets
 *           0x801F3DE0, 0x801F3E7C, 0x801F44B4 and 0x801F3ADC here against that
 *           overlay's own spawn, passes and renderer) and the re-arm immediate
 *           at +0xC8 (0x10 here, 0x80 there), so the statement order, operand
 *           forms and offset spelling come from that exact body with this
 *           span's own constants and callee bindings. The pointer word at
 *           0x801F4E1C is entry 6 of the 0x801F4E04 handler row that the exact
 *           dispatcher dispatchWorkState3 indexes with work byte 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimPassesIntegrateReload(
    void) {
  u8 tick;
  u8* work;
  u32* words;

  tick = D_1F800044[6]++;
  if ((tick & 3) == 0) {
    claimFreeWorkRecord();
  }
  tickCentreRimRecords();
  drawEffectEntriesAdvance();
  renderBeamBetweenPoints(D_1F800044 + 0x18, D_1F800044 + 0x34, 0x40);
  work = D_1F800044;
  words = (u32*)work;
  words[3] -= 0x800;
  words[4] -= 0x200;
  words[6] += words[3];
  words[7] += words[4];
  work[3] -= 4;
  if (--D_1F800044[9] == 0) {
    D_1F800044[9] = 0x10;
    D_1F800044[1]++;
  }
}
