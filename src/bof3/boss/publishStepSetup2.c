#include "bof3/bof3.h"

typedef void (*Boss03816StepHandler)(u8 index);

typedef struct {
  Boss03816StepHandler handler;
  void *data;
  void *row;
  u8 unk_0C[0x14];
  u32 flags;
} Boss03816Step;

/* This payload's data row at 0x800C1C10, the 0x8C bytes the Splat `textbin`
 * row places at the end of the code segment: its first 0x14 bytes are the byte
 * and flag run this publisher installs, and the pointer runs it also holds
 * start at 0x800C1C24, at 0x800C1C54 and at 0x800C1C60. 0x800C1C1C is that
 * run's own +0xC word, inside it and not a row boundary, so it is referenced as
 * its own data symbol rather than as a row start. */
extern u8 tableStepDataRow; /* @source 0x800C1C10 @kind data */
extern u8 D_800C1C1C; /* @source 0x800C1C1C @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed step dispatcher at 0x800C19E4: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C1C90
 * run, the 0x80-byte offset inside the same 0x800C1C10 row. */
void dispatchIndexedHandler3(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup -- this payload calls it at 0x800C19CC, and 0x800C1C68 and
 * 0x800C1D40 of BIN/BOSS/BOSS008.EMI and BIN/BOSS/BOSS034.EMI do the same; it
 * takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1980
 * @behavior Step setup of this overlay's work state machine, entry 0 of the
 * handler run based at 0x800C1C60: publishes three words into the current enemy
 * work record loaded from 0x801EB4E8 -- the data row pointer 0x800C1C10 into
 * +0xEC, the step dispatcher dispatchIndexedHandler3
 * into +0xE4 and the in-row pointer
 * 0x800C1C1C into +0xE8 -- then raises bit 0x8 of the record's +0x104 flag
 * word, stores 2 into the state byte at +1 of the work record the main program
 * publishes at the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence.
 * No jal in the payload names 0x800C1980: its only in-image reference is the
 * word 0x800C1C60 of that same data row, and func_800C193C dispatches on that
 * very state byte, so writing 2 hands the next step to the run's entry 2. The
 * role of the 0x8 bit in the +0x104 flag word is not established here, and
 * nothing in the payload reads the +0x104 word back. The body equals the first
 * 0x54 bytes of this payload's own installFlaggedIndexedStep apart from the installed
 * dispatcher's immediate, and it differs from the already-exact publishers
 * publishWorkStepHandlerAndDataThenSetStateTo2BossBoss03016_800C1848 and
 * publishWorkStepHandlerAndDataThenSetStateTo2BossBoss00716_800C1864 only by
 * that +0x104 read-modify-write; both prologue and return path place the
 * boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishStepSetup2(
    void) {
  u8 *work = battleCurrentEnemyWork;
  Boss03816Step *step = (Boss03816Step *)(work + 0xE4u);

  step->row = &tableStepDataRow;
  step->handler = dispatchIndexedHandler3;
  step->data = &D_800C1C1C;
  step->flags |= 8u;
  SPAD_PTR_SLOT(u8, 0x44u)[1] = 2;
  advanceFrontWorkSequence();
}
