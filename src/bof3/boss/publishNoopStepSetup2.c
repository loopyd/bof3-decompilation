#include "bof3/bof3.h"

typedef void (*Boss00816StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C2640 data row, the 320 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C264C is that row's +0xC word and 0x800C2658 is its
 * +0x18 word, so each is referenced as its own data symbol rather than as a row
 * start. */
extern u8 D_800C264C; /* @source 0x800C264C @kind data */
extern u8 D_800C2658; /* @source 0x800C2658 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed no-op run dispatcher at 0x800C1F4C: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2774
 * run, whose three words are the inert handlers 0x800C1F84, 0x800C1F8C and
 * 0x800C1F94. */
void callIndexedHandler4(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup, for example 0x800C1C68 and 0x800C1D1C of BIN/BOSS/BOSS008.EMI
 * and BIN/BOSS/BOSS034.EMI; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1EF4
 * @behavior Entry 0 of the overlay state run based at 0x800C2744, the table the
 * state dispatcher callStateTable2744Boss indexes
 * with the work record's dispatch byte at +1. It publishes three words into the
 * current enemy work record loaded from 0x801EB4E8 -- the data block pointer
 * 0x800C264C into +0xEC, the no-op-run step handler
 * callIndexedHandler4 into +0xE4 and the in-row data
 * pointer 0x800C2658 into +0xE8 -- then stores 2 into the state byte at +1 of
 * the work record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and calls advanceFrontWorkSequence. Instruction for instruction identical to
 * the exact sibling publisher publishNoopStepSetup
 * of this same payload apart from the handler address stored into +0xE4, which
 * is the only differing immediate the two bodies carry; both prologue and
 * return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishNoopStepSetup2(void) {
  u8 *work = battleCurrentEnemyWork;

  FIELD_REF(void *, work, 0xECu) = &D_800C264C;
  FIELD_REF(Boss00816StepHandler, work, 0xE4u) =
      callIndexedHandler4;
  FIELD_REF(void *, work, 0xE8u) = &D_800C2658;
  SPAD_PTR_SLOT(u8, 0x44u)[1] = 2;
  advanceFrontWorkSequence();
}
