#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into. The original takes the pointer into a register for the
 * record mark at offset 0x2A and re-reads the cell for each of the byte stores
 * that follow the accumulation pass. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Shared main-program effect submitter at 0x8014D8D4; its answer is not read
 * here. */
u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* Shared main-program readiness helper at 0x8014DAEC; its answer is not read
 * here. */
void stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* Shared main-program enemy accumulation pass at 0x801E54EC: it raises the
 * scratch work flag 0x40 and leaves 2, 0, 0 in work bytes +1..+3. */
void func_801E54EC(void); /* @source 0x801E54EC */

/* @source 0x800C18E4
 * @behavior Overlay state handler at entry 16 of the eighteen-word work-byte-1
 * handler run 0x800C1ACC and entry 4 of the six-word work-byte-2 run
 * 0x800C1AFC, reached by no jal in this payload. It submits effect id 1 through
 * the shared helper 0x8014D8D4, marks byte 0x2A of the work record published at
 * the scratchpad pointer cell 0x1F800044 with 1, runs the shared readiness
 * helper 0x8014DAEC and the enemy accumulation pass 0x801E54EC, then overrides
 * the state that pass leaves: it raises bit 0x1000 of word 0x100 of the current
 * enemy work record published at 0x801EB4E8, clears bit 0x40 of byte 0 of the
 * scratchpad work record and writes 3, 0, 0 into that record bytes 1, 2 and 3.
 * The pointer-cell load sits before the store at 0x2A, whose store fills the
 * delay slot of the readiness call, and the cell is reloaded for each of the
 * byte updates after the pass. The 0x18-byte frame only keeps $ra at 0x10
 * across the calls. It takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Byte evidence: the 0x68-byte tail from 0x800C1910 is byte-identical to the
 * tail of the exact sibling accumulateEnemyRearm at 0x800C1938 of
 * BIN/BOSS/BOSS022.EMI#13. The 0x2C-byte prefix has the statement order and
 * operand forms of the exact sibling stateAccumulateRearm at 0x800C1CB0 of
 * BIN/BOSS/BOSS025.EMI#13, differing in the effect id (1 here, 0xF there) and
 * in the 1 stored at work byte 0x2A where that sibling stores zero, which moves
 * the scratchpad pointer to $v1 and materializes 1 in $v0. A scan of every
 * extracted payload under out/binaries finds this 0x94-byte span only at offset
 * 0xE4 of this payload.
 */
void stateAccumulateEnemyRearm(void) {
  u8 *work;
  u8 *spad;

  func_8014D8D4(1u);
  scratchpadWorkPointer[0x2A] = 1u;
  stepActiveWorkSequence();
  func_801E54EC();
  work = battleCurrentEnemyWork;
  spad = scratchpadWorkPointer;
  FIELD_REF(u32, work, 0x100u) |= 0x1000u;
  spad[0] &= 0xBFu;
  scratchpadWorkPointer[1] = 3u;
  scratchpadWorkPointer[2] = 0u;
  scratchpadWorkPointer[3] = 0u;
}
