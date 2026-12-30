#include "bof3/bof3.h"
#include "bof3/bossIndexedStep.h"

/* @target emi/boss/boss001/13 */
typedef void (*Boss00113StepHandler)(u8 index);

/* The data row pointer this installer publishes comes from this payload's
 * reviewed `textbin` row stateStepDataTable, which spans 0x800C217C through
 * the end of the payload at 0x800C227C. 0x800C21AC is word 12 of that row,
 * an interior word rather than a row boundary, so it is referenced as its own
 * data symbol rather than as a row start. */
extern u8 stateStepDataTable; /* @source 0x800C217C @kind data */

extern u8 indexedStepParameterTable; /* @source 0x800C21AC @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and the battle overlays read back; this installer writes its three handler
 * words. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Scratchpad work-object pointer cell: the battle code publishes the scratch
 * work record here, and its byte at +1 is the dispatch state the overlay
 * entry dispatcher callStateTable21Boss reads. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* This payload's byte-indexed handler dispatcher at 0x800C1AF0: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2210
 * handler table in this overlay payload. */
void callIndexedHandler(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup; it takes no arguments and returns none here. The residency
 * probes for caller 0x800C18A4 confirm the main-executable link. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

extern u8 indexedStepRowTable; /* @source 0x800C2194 @kind data */

extern u8 stepParameterTable; /* @source 0x800C21B4 @kind data */

void callIndexedHandler2(u8 index);

/* @source 0x800C1864
 * @behavior Installer of this overlay's step state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer stateStepDataTable (0x800C217C) into +0xEC, the handler
 * dispatcher callIndexedHandler (0x800C1AF0) into +0xE4 and the row word
 * indexedStepParameterTable (stateStepDataTable + 0x30, word 12 of that row) into +0xE8 --
 * then stores 2 into the state byte at +1 of the work record the main program
 * publishes at the scratchpad pointer cell 0x1F800044 and calls
 * advanceFrontWorkSequence. That state byte is the value callStateTable21Boss
 * indexes its code-pointer run based at 0x800C21BC by, and word 0 of that run
 * is this function, so writing 2 selects entry 2 instead of re-entering this
 * installer. The state byte store fills the call's delay slot and the
 * 0x18-byte frame only keeps $ra at 0x10. The C shape copies the exact
 * sibling at 0x800C1848 (publishStepDataBoss) of BIN/BOSS/BOSS033.EMI#16,
 * whose 0x58-byte span shares this function's prologue, three pointer
 * materializations, state-byte store and call, differing in the three
 * materialized address immediates; this seed keeps its statement order,
 * operand forms and declaration style and writes this payload's own literals.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(installIndexedStep, Boss00113StepHandler,
                                   &stateStepDataTable, callIndexedHandler,
                                   &indexedStepParameterTable, scratchpadWorkPointer)

/* @source 0x800C1B84
 * @behavior Always stores 0x800C2194, callIndexedHandler2 and 0x800C21B4 at
 * current enemy work offsets +0xEC, +0xE4 and +0xE8 respectively, then sets
 * scratchpadWorkPointer[1] to 2 and calls advanceFrontWorkSequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(installIndexedStep2, Boss00113StepHandler,
                                   &indexedStepRowTable, callIndexedHandler2,
                                   &stepParameterTable, scratchpadWorkPointer)

/* @target emi/boss/boss002/16 */
typedef void (*Boss00216StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1F9C data row, the 244 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1F9C is that row's own label; 0x800C1FAC is its +0x10
 * word, the 0x0600 halfword run inside the row and not a row boundary, so it is
 * referenced as its own data symbol rather than as a row start. */
extern u8 stepDispatchTable; /* @source 0x800C1F9C @kind data */

extern u8 D_800C1FAC; /* @source 0x800C1FAC @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed handler dispatcher at 0x800C19C8: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C1FF4
 * run that this publisher writes into the work record's handler slot. */
void callIndexedHandler1(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup, for example 0x800C1C68 and 0x800C1D40 of BIN/BOSS/BOSS008.EMI
 * and BIN/BOSS/BOSS034.EMI; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* This payload's byte-indexed handler dispatcher at 0x800C1C08: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2048
 * run, whose entries 0 through 2 are the noop handlers at 0x800C1C40,
 * 0x800C1C48 and 0x800C1C50. It was an `asm` boundary in this target when this
 * publisher was lifted, so it is named here by the semantic name it was later
 * lifted under. */
void callIndexedTable2048(u8 index);

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1F9C into +0xEC, the byte dispatcher
 * callIndexedHandler1 into +0xE4 and the in-row data
 * pointer 0x800C1FAC (0x800C1F9C + 0x10) into +0xE8 -- then stores 2 into the
 * state byte at +1 of the work record the main program publishes at the
 * scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence. That state byte is
 * the value the overlay's entry dispatcher at 0x800C1804 scales by four against
 * its handler run at 0x800C1FBC, and this function is that run's entry 0 (the
 * word at 0x800C1FBC), so writing 2 makes the next dispatch call the
 * main-program handler 0x801E35D8 instead of re-entering this installer. No jal
 * names 0x800C1848 and the run word is its only in-image reference, so the
 * overlay entry dispatcher reaches it. Compared with the payload's other
 * publisher at 0x800C1AEC, whose source gated exact, this 0x58-byte span differs
 * in one word only, the low immediate of the dispatcher materialization (0x1C08
 * there, 0x19C8 here); this seed copied that body's statement order, operand
 * forms and declaration style and writes this payload's own literals. Both
 * prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler, Boss00216StepHandler,
                                   &stepDispatchTable, callIndexedHandler1,
                                   &D_800C1FAC, SPAD_PTR_SLOT(u8, 0x44u))

/* @source 0x800C1AEC
 * @behavior Step setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1F9C into +0xEC, the byte dispatcher
 * callIndexedTable2048 into +0xE4 and the in-row data
 * pointer 0x800C1FAC (0x800C1F9C + 0x10) into +0xE8 -- then stores 2 into the
 * state byte at +1 of the work record the main program publishes at the
 * scratchpad pointer cell 0x1F800044 and calls
 * advanceFrontWorkSequence. The unselected sibling at 0x800C1B88 writes the same state
 * byte with 3 and clears the bytes at +2 and +3, so +1 is the overlay's state
 * selector and 2 is the step this publisher hands to. No jal names 0x800C1AEC;
 * its sole in-image reference is the table word 0x800C2000, entry 3 of the
 * 0x800C1FF4 handler table the dispatcher at 0x800C19C8 indexes, so the main
 * program reaches it through that dispatch. The body is instruction-for-
 * instruction identical to the already-exact siblings at 0x800C1864 of
 * boss007/16, 0x800C1848 of boss030/16 and 0x800C1D1C of boss008/16, differing
 * only in the addresses it installs and calls. Both prologue and return path
 * place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepSetup2, Boss00216StepHandler,
                                   &stepDispatchTable, callIndexedTable2048,
                                   &D_800C1FAC, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss004/13 */
typedef void (*Boss00413StepHandler)(u8 index);

extern u8* battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */
extern u32 stateStepDataTable[];   /* @source 0x800C2720 @kind data */
extern u32 D_800C2738;             /* @source 0x800C2738 @kind data */

void callIndexedHandler5(u8 index); /* @source 0x800C1BBC */
void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C18A4
 * @behavior Install the step table, indexed handler and address of the word
 * at 0x800C2738 in the current enemy record. Set byte 1 of the scratchpad
 * work record to 2 before advancing the front work sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(installIndexedStepHandler, Boss00413StepHandler,
                                   stateStepDataTable, callIndexedHandler5,
                                   &D_800C2738, SPAD_PTR_SLOT(u8, 0x44))

/* @target emi/boss/boss007/16 */
typedef void (*Boss00716StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1D78 data row, the 160 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1D78 is that row's own label; 0x800C1D90 is its +0x18
 * word, the flag-byte run inside the row and not a row boundary, so it is
 * referenced as its own data symbol rather than as a row start. */
extern u8 stateStepDataTable; /* @source 0x800C1D78 @kind data */
extern u8 D_800C1D90; /* @source 0x800C1D90 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed step dispatcher at 0x800C18BC: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C1DD0
 * run, the 0x58-byte offset inside the same 0x800C1D78 row, whose entries 0
 * through 2 are the noop handlers at 0x800C18F4, 0x800C18FC and 0x800C1904 and
 * whose entry 3 is the step-setup publisher at 0x800C1950. */
void callIndexedHandler(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup, for example 0x800C1C68 and 0x800C1D40 of BIN/BOSS/BOSS008.EMI
 * and BIN/BOSS/BOSS034.EMI; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1864
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1D78 into +0xEC, the byte dispatcher
 * callIndexedHandler into +0xE4 and the flag-byte
 * pointer 0x800C1D90 (0x800C1D78 + 0x18, inside that same row) into +0xE8 --
 * then stores 2 into the state byte at +1 of the work record the main program
 * publishes at the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence.
 * That state byte is the value callWorkStepTable
 * indexes its 0x800C1DA0 table by (row 0x800C1D78 + 0x28), and the word
 * 0x800C1864 is entry 0 of that table, so writing 2 leaves this entry for entry
 * 2; no jal names 0x800C1864 and the sole in-image reference is that table
 * word, so the overlay entry calls it. The body is instruction-for-instruction
 * identical to the already-exact sibling
 * publishWorkStepHandlerAndDataThenSetStateTo2BossBoss03016_800C1848, differing
 * only in the %hi/%lo immediates of what it installs. Both prologue and return
 * path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepSetup, Boss00716StepHandler,
                                   &stateStepDataTable, callIndexedHandler,
                                   &D_800C1D90, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss008/16 */
typedef void (*Boss00816StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C2640 data row, the 320 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C264C is that row's +0xC word, the eight-byte 0x00
 * through 0x07 index run, and 0x800C2658 is its +0x18 word, the two 0x0600
 * halfwords; both sit inside the row and not on a row boundary, so each is
 * referenced as its own data symbol rather than as a row start. */
extern u8 D_800C264C; /* @source 0x800C264C @kind data */

extern u8 D_800C2658; /* @source 0x800C2658 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed step dispatcher at 0x800C1C88: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C26C0
 * run, whose entries 0 through 2 are the noop handlers at 0x800C1CC0,
 * 0x800C1CC8 and 0x800C1CD0 and whose entry 3 is the publisher at 0x800C1D1C. */
void callIndexedStepHandler(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup, for example 0x800C1C68 and 0x800C1D40 of BIN/BOSS/BOSS008.EMI
 * and BIN/BOSS/BOSS034.EMI; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* This payload's byte-indexed step dispatcher at 0x800C1D74: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C26FC
 * run, whose entries 0 through 2 are the noop handlers at 0x800C1DAC,
 * 0x800C1DB4 and 0x800C1DBC and whose entry 3 is the publisher at 0x800C1E08. */
void callIndexedTable26fc(u8 index);

/* This payload's byte-indexed no-op run dispatcher at 0x800C1E60: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2738
 * run, whose three words are the inert handlers 0x800C1E98, 0x800C1EA0 and
 * 0x800C1EA8. */
void callIndexedHandler3(u8 index);

/* This payload's byte-indexed no-op run dispatcher at 0x800C1F4C: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2774
 * run, whose three words are the inert handlers 0x800C1F84, 0x800C1F8C and
 * 0x800C1F94. */
void callIndexedHandler4(u8 index);

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * block pointer 0x800C264C into +0xEC, the byte dispatcher
 * callIndexedStepHandler into +0xE4 and the in-row data
 * pointer 0x800C2658 into +0xE8 -- then stores 2 into the state byte at +1 of
 * the work record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and calls advanceFrontWorkSequence. That state byte is the value the overlay
 * dispatcher callStateTable2660Boss scales by four
 * against the handler run based at 0x800C2660, and this function is that run's
 * entry 0 (the word at 0x800C2660), so writing 2 makes the next dispatch call
 * the main-program handler 0x801E35D8 instead of re-entering this installer. No
 * jal names 0x800C1848 and the run word is its only in-image reference, so the
 * overlay entry dispatcher reaches it. The body re-reads the pointer cell for
 * the state byte after the three stores. Compared with the payload's other
 * publisher at 0x800C1D1C, whose source gated exact, this 0x58-byte span
 * differs in one word only, the low immediate of the dispatcher
 * materialization (0x1C88 here, 0x1D74 there); this seed copied that body's
 * statement order, operand forms and declaration style and writes this
 * payload's own literals. Both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishStepDataSet, Boss00816StepHandler,
                                   &D_800C264C, callIndexedStepHandler,
                                   &D_800C2658, SPAD_PTR_SLOT(u8, 0x44u))

/* @source 0x800C1D1C
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * block pointer 0x800C264C into +0xEC, the byte dispatcher
 * callIndexedTable26fc into +0xE4 and the in-row data
 * pointer 0x800C2658 into +0xE8 -- then stores 2 into the state byte at +1 of
 * the work record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and calls advanceFrontWorkSequence. That state byte is the value the overlay
 * dispatchers at 0x800C1CD8, 0x800C1DC4 and 0x800C1EB0 index their 0x800C26CC,
 * 0x800C2708 and 0x800C2744 run bases by, and the word 0x800C1D1C is entry 0 of
 * the 0x800C26CC one, its only in-image reference, so no jal names it and the
 * overlay entry calls it. Both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishStepHandlerData, Boss00816StepHandler,
                                   &D_800C264C, callIndexedTable26fc,
                                   &D_800C2658, SPAD_PTR_SLOT(u8, 0x44u))

/* @source 0x800C1E08
 * @behavior Step-3 handler of this overlay's work state machine and entry 0 of
 * the 0x800C2708 run: index 3 of the 0x800C26FC run that the step dispatcher
 * callIndexedTable26fc selects from. It publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * block pointer 0x800C264C into +0xEC, the no-op-run step handler
 * callIndexedHandler3 into +0xE4 and the in-row data
 * pointer 0x800C2658 into +0xE8 -- then stores 2 into the state byte at +1 of
 * the work record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and calls advanceFrontWorkSequence. Instruction for instruction identical to
 * the exact sibling publisher at 0x800C1D1C of this same payload apart from the
 * handler address stored into +0xE4, which is the only differing immediate the
 * two bodies carry; both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishNoopStepSetup, Boss00816StepHandler,
                                   &D_800C264C, callIndexedHandler3,
                                   &D_800C2658, SPAD_PTR_SLOT(u8, 0x44u))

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
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishNoopStepSetup2, Boss00816StepHandler,
                                   &D_800C264C, callIndexedHandler4,
                                   &D_800C2658, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss014/16 */
typedef void (*Boss01416StepHandler)(u8 index);

extern u8 resourceStepData; /* @source 0x800C1B28 @kind data */
extern u8 stepParameterTable; /* @source 0x800C1B34 @kind data */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */
void callIndexedHandler8(u8 index);
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Install the resource row, indexed handler and row word at +0xC
 * in the current enemy record. Set scratchpad work byte 1 to 2 before
 * advancing the front work sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(installIndexedStep, Boss01416StepHandler,
                                   &resourceStepData, callIndexedHandler8,
                                   &stepParameterTable, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss015/16 */
typedef void (*Boss01516StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C199C textbin row, the 80 bytes the reviewed Splat layout places at
 * 0x800C199C through the 0x800C19EC that ends the segment. 0x800C199C is that
 * row's own label; 0x800C19A8 is its +0xC word, inside the row and not a row
 * boundary, so it is referenced as its own data symbol rather than as a row
 * start. */
extern u8 resourceStepData; /* @source 0x800C199C @kind data */
extern u8 stepParameterTable; /* @source 0x800C19A8 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back, the same cell the exact sibling publishers
 * of BIN/BOSS/BOSS028.EMI#16 and BIN/BOSS/BOSS030.EMI#16 write. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's step dispatcher at 0x800C18A0: it masks its argument with
 * 0xFF, scales it by four and calls the entry of the 0x800C19E0 handler run. */
void dispatchIndexedHandler(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C199C into +0xEC, the step dispatcher
 * dispatchIndexedHandler into +0xE4 and the data pointer
 * 0x800C19A8 (0x800C199C + 0xC, inside that same row) into +0xE8 -- then stores
 * 2 into the state byte at +1 of the work record the main program publishes at
 * the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence. That state
 * byte is the value callStateTable19Boss indexes
 * its twelve-word 0x800C19B0 run by, and this function is that run's entry 0
 * (the word at 0x800C19B0), so writing 2 selects its third entry, 0x801E35D8,
 * instead of re-entering this installer; no jal reaches it and the table word is
 * its only in-image reference, so the overlay entry does. The state byte store
 * fills the call's delay slot and the 0x18-byte frame only keeps $ra at 0x10.
 * The two stored row pointers are the only difference from the publisher at
 * 0x800C1848 of BIN/BOSS/BOSS030.EMI#16, an exact sibling whose 0x58-byte span
 * compares equal word for word except those two low immediates, 0x1AB4 and
 * 0x1ACC there; this seed copies its statement order, operand forms and
 * declaration style and writes this payload's own literals. Both prologue and
 * return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler1, Boss01516StepHandler,
                                   &resourceStepData, dispatchIndexedHandler,
                                   &stepParameterTable, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss017/16 */
typedef void (*Boss01716StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1A70 data row, the 144 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1A70 is that row's own label; 0x800C1A94 is its +0x24
 * word, the 0x0600-tagged block the row holds ahead of its 21-word pointer run,
 * inside the row and not a row boundary, so it is referenced as its own data
 * symbol rather than as a row start. */
extern u8 workStepPointerTable; /* @source 0x800C1A70 @kind data */
extern u8 D_800C1A94; /* @source 0x800C1A94 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed dispatcher at 0x800C1964: it masks its argument
 * with 0xFF, scales it by four and calls the entry of the 0x800C1AF4 handler
 * table, which holds the three inert handlers 0x800C199C, 0x800C19A4 and
 * 0x800C19AC. */
void callIndexedHandler10(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1A70 into +0xEC, the step dispatcher
 * callIndexedHandler10 into +0xE4 and the in-row data
 * pointer 0x800C1A94 (0x800C1A70 + 0x24) into +0xE8 -- then stores 2 into the
 * state byte at +1 of the work record the main program publishes at the
 * scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence, the store sitting
 * in that call's delay slot. The state byte is the value the payload's own
 * callWorkStepTable indexes its handler run at
 * 0x800C1AAC by, and word 0 of that run is this function's address, so writing
 * 2 makes the next dispatch select the main-executable handler 0x801E35D8
 * (word 2) instead of re-entering this installer. That run word is this
 * function's only in-image reference and no jal in the payload reaches it, so
 * the overlay entry calls it and its argument list is empty. Same body as the
 * exact publishers at 0x800C1848 of BIN/BOSS/BOSS002.EMI#16, BOSS008.EMI#16,
 * BOSS015.EMI#16 and BOSS030.EMI#16: this 0x58-byte span equals those spans
 * byte for byte apart from the three stored literals, each of which lies in
 * this payload's own 0x800C page. Both prologue and return path place the
 * boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler3, Boss01716StepHandler,
                                   &workStepPointerTable, callIndexedHandler10,
                                   &D_800C1A94, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss021/16 */
typedef void (*Boss02116StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1CB0 data row, the 184 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1CB0 is that row's own label; 0x800C1CC8 is its +0x18
 * word, inside the row and not a row boundary, so it is referenced as its own
 * data symbol rather than as a row start. */
extern u8 workStepPointerTable; /* @source 0x800C1CB0 @kind data */

extern u8 D_800C1CC8; /* @source 0x800C1CC8 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's step dispatcher at 0x800C198C: it masks its argument with 0xFF,
 * scales it by four and calls the entry of the 0x800C1D20 run, which is word 18
 * of the 0x800C1CB0 row's pointer run. */
void callIndexedHandler23(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1CB0 data row, the 184 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1CBC is that row's +0xC word and 0x800C1CD0 its +0x20
 * word; both sit inside the row rather than on a row boundary, so each is
 * referenced as its own data symbol instead of as a row start. */
extern u8 D_800C1CBC; /* @source 0x800C1CBC @kind data */

extern u8 D_800C1CD0; /* @source 0x800C1CD0 @kind data */

/* The step handler this publisher installs at +0xE4: it masks its argument with
 * 0xFF, scales it by four and calls the entry of the 0x800C1D5C run, whose
 * first three words are the no-op handlers 0x800C1AB8, 0x800C1AC0 and
 * 0x800C1AC8. */
void callIndexedHandler14(u8 index);

/* @source 0x800C1860
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1CB0 into +0xEC, the step dispatcher
 * callIndexedHandler23 into +0xE4 and the data pointer
 * 0x800C1CC8 (0x800C1CB0 + 0x18, inside that same row) into +0xE8 -- then
 * stores 2 into the state byte at +1 of the work record the main program
 * publishes at the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence.
 * The state byte is the value the dispatcher at 0x800C181C indexes the
 * 0x800C1CD8 run by, and word 0 of that run is this function's own address, so
 * writing 2 selects 0x801E35D8, a main-program handler, instead of re-entering
 * this function.
 * That data word is this function's only in-image reference and no jal in the
 * payload reaches it, so the overlay entry does. Instruction for instruction
 * identical to the exact sibling publisher at 0x800C1848 of
 * BIN/BOSS/BOSS030.EMI#16 apart from the three stored addresses, which is the
 * only difference the two payloads carry. Both prologue and return path place
 * the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler2, Boss02116StepHandler,
                                   &workStepPointerTable, callIndexedHandler23,
                                   &D_800C1CC8, SPAD_PTR_SLOT(u8, 0x44u))

/* @source 0x800C1A28
 * @behavior Step-3 handler of this overlay's work state machine: index 3 of the
 * 0x800C1D20 run that the step dispatcher
 * callIndexedHandler23 installs, so it publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1CBC into +0xEC, the no-op-run step dispatcher
 * callIndexedHandler14 into +0xE4 and the data pointer
 * 0x800C1CD0 into +0xE8 -- then stores 2 into the state byte at +1 of the work
 * record the main program publishes at the scratchpad pointer cell 0x1F800044
 * and calls advanceFrontWorkSequence, handing the next step to the main-program handler
 * 0x801E35D8 at index 2 of the 0x800C1CD8 run. The 0x800C1D20 run entry at
 * index 3 is this function's only in-image reference, so the dispatcher reaches
 * it. Instruction for instruction identical to the exact sibling publisher at
 * 0x800C1860 apart from the three stored addresses, which is the only
 * difference the two step publishers carry. Both prologue and return path
 * place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishNoopStepData, Boss02116StepHandler,
                                   &D_800C1CBC, callIndexedHandler14,
                                   &D_800C1CD0, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss024/16 */
typedef void (*Boss02416StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1B44 `textbin` row, the 140 bytes the reviewed Splat layout places at
 * 0x800C1B44 through the 0x800C1BD0 that ends the segment. That row holds this
 * overlay's 0x800C1B58 state run, the 0x800C1B88 dispatcher run and the record
 * view the work record points at. 0x800C1B44 is the row's own label; 0x800C1B50
 * is its +0xC word, the 0x0600 followed by 0xFFFF halfword pair inside the row
 * and not a row boundary, so it is referenced as its own data symbol rather than
 * as a row start. */
extern u8 resourceStepData; /* @source 0x800C1B44 @kind data */
extern u8 D_800C1B50; /* @source 0x800C1B50 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back, the same cell the sibling publishers of
 * BIN/BOSS/BOSS028.EMI#16 and BIN/BOSS/BOSS030.EMI#16 write. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed step dispatcher at 0x800C18A0: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C1B88
 * run, whose entries 0 through 2 are the noop handlers at 0x800C18D8,
 * 0x800C18E0 and 0x800C18E8 and whose entry 3 is the span at 0x800C1934. */
void dispatchIndexedHandler6(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1B44 into +0xEC, the step dispatcher
 * dispatchIndexedHandler6 into +0xE4 and the data pointer
 * 0x800C1B50 (0x800C1B44 + 0xC, inside that same row) into +0xE8 -- then stores
 * 2 into the state byte at +1 of the work record the main program publishes at
 * the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence. That state
 * byte is the value callWorkStepTable scales by
 * four against its 0x800C1B58 run, whose entry 0 is the word 0x800C1848, so
 * writing 2 selects that run's entry 2, 0x801E35D8, instead of re-entering this
 * installer; a scan of the payload finds the word 0x800C1848 at 0x800C1B58 only
 * and no jal names it, so the overlay entry does. The state byte store fills the
 * call's delay slot and the 0x18-byte frame only keeps $ra at 0x10. Compared
 * with the publisher at 0x800C1848 of BIN/BOSS/BOSS030.EMI#16, whose 0x58-byte
 * span differs from this one in two words only, the low immediates 0x1B44 for
 * 0x1AB4 and 0x1B50 for 0x1ACC of those pointer materializations, this seed
 * copies that body's statement order, operand forms and declaration style and
 * writes this payload's own literals. Both prologue and return path place the
 * boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler5, Boss02416StepHandler,
                                   &resourceStepData, dispatchIndexedHandler6,
                                   &D_800C1B50, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss028/16 */
typedef void (*Boss02816StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C2140 textbin row, the 64 bytes the reviewed Splat layout places at
 * 0x800C2140 through the 0x800C217F that ends where the 0x800C2180 row begins.
 * 0x800C2140 is that row's own label; 0x800C214C is its +0xC word, inside the
 * row and not a row boundary, so it is referenced as its own data symbol rather
 * than as a row start. */
extern u8 boss028DataHandlerTable; /* @source 0x800C2140 @kind data */
extern u8 D_800C214C; /* @source 0x800C214C @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back, the same cell the exact sibling publisher
 * of BIN/BOSS/BOSS030.EMI#16 writes. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed step dispatcher at 0x800C1AF0: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2198
 * handler run. */
void callIndexedHandler32(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C2140 into +0xEC, the step dispatcher
 * callIndexedHandler32 into +0xE4 and the data pointer
 * 0x800C214C (0x800C2140 + 0xC, inside that same row) into +0xE8 -- then stores
 * 2 into the state byte at +1 of the work record the main program publishes at
 * the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence. That state
 * byte is the value callStateTable2154Boss indexes
 * its eleven-word 0x800C2154 run by, and this function is that run's entry 0
 * (the word at 0x800C2154), so writing 2 selects its third entry, 0x801E35D8,
 * instead of re-entering this installer; no jal reaches it and the table word is
 * its only in-image reference, so the overlay entry does. The three stored
 * addresses are the only difference from the publisher at 0x800C1848 of
 * BIN/BOSS/BOSS030.EMI#16, an exact sibling whose 0x58-byte span compares equal
 * word for word except the three low immediates of these pointer
 * materializations, 0x1AB4, 0x18A0 and 0x1ACC there; this seed copies its
 * statement order, operand forms and declaration style and writes this payload's
 * own literals. Both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler4, Boss02816StepHandler,
                                   &boss028DataHandlerTable, callIndexedHandler32,
                                   &D_800C214C, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss029/16 */
typedef void (*Boss02916StepHandler)(u8 index);

extern u8 resourceStepData; /* @source 0x800C19A8 @kind data */
extern u8 stepParameterTable; /* @source 0x800C19B4 @kind data */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */
void callIndexedHandler34(u8 index);
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Always store the row, indexed handler and row+0xC pointers in
 * current enemy work at +0xEC, +0xE4 and +0xE8, set scratchpad work byte 1
 * to 2, then advance the front work sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(installIndexedStep, Boss02916StepHandler,
                                   &resourceStepData, callIndexedHandler34,
                                   &stepParameterTable, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss030/16 */
typedef void (*Boss03016StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1AB4 data row, the 160 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1AB4 is that row's own label; 0x800C1ACC is its +0x18
 * word, inside the row and not a row boundary, so it is referenced as its own
 * data symbol rather than as a row start. */
extern u8 resourceStepData; /* @source 0x800C1AB4 @kind data */

extern u8 D_800C1ACC; /* @source 0x800C1ACC @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back; 0x801E24F8 of BIN/BATTLE/BATTLE.EMI#03
 * reads it as one of the two cells that name the current work record. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's step dispatcher at 0x800C18A0: it masks its argument with 0xFF,
 * scales it by four and calls the entry of the 0x800C1B0C run, whose entries 0
 * through 2 are the noop handlers at 0x800C18D8, 0x800C18E0 and 0x800C18E8 and
 * whose entry 3 is the sibling publisher at 0x800C1934. */
void dispatchIndexTable(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup, for example 0x800C1C68 and 0x800C1D40 of BIN/BOSS/BOSS008.EMI
 * and BIN/BOSS/BOSS034.EMI; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* The two data pointers this publisher installs come from this payload's
 * 0x800C1AB4 data row, the 160 bytes the Splat `textbin` row places at the end
 * of the segment. 0x800C1AC0 is that row's +0xC word, the six halfwords
 * 0x0080, 0x0282, 0x0383, 0x0282, 0x0080 and 0x0000, and 0x800C1AD4 is its
 * +0x20 word, the 0x0600 halfword followed by three 0xFFFF sentinels; both sit
 * inside the row and not on a row boundary, so each is referenced as its own
 * data symbol rather than as a row start. */
extern u8 D_800C1AC0; /* @source 0x800C1AC0 @kind data */

extern u8 D_800C1AD4; /* @source 0x800C1AD4 @kind data */

/* This payload's byte-indexed step dispatcher at 0x800C198C: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C1B48
 * run, whose entries 0 through 2 are the noop handlers at 0x800C19C4,
 * 0x800C19CC and 0x800C19D4. */
void dispatchIndexTable2(u8 index);

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C1AB4 into +0xEC, the step dispatcher
 * dispatchIndexTable into +0xE4 and the data pointer
 * 0x800C1ACC (0x800C1AB4 + 0x18, inside that same row) into +0xE8 -- then
 * stores 2 into the state byte at +1 of the work record the main program
 * publishes at the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence.
 * The state byte is the value callWorkStepTable
 * and callWorkStepTable2 index their 0x800C1ADC
 * and 0x800C1B18 tables by, so writing 2
 * selects the next handler instead of re-entering this one: the word
 * 0x800C1848 at 0x800C1ADC is entry 0 of that state table and this function's
 * only in-image reference, so no jal reaches it and the overlay entry does. The
 * three stored addresses are the only difference from the sibling publisher at
 * 0x800C1934, entry 3 of the 0x800C1B0C step run, which installs a different
 * pair of row pointers and the dispatcher 0x800C198C and also leaves the state
 * byte at 2. Both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepData, Boss03016StepHandler,
                                   &resourceStepData, dispatchIndexTable,
                                   &D_800C1ACC, SPAD_PTR_SLOT(u8, 0x44u))

/* @source 0x800C1934
 * @behavior Step setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the in-row
 * data pointer 0x800C1AC0 into +0xEC, the byte dispatcher
 * dispatchIndexTable2 into +0xE4 and the in-row data
 * pointer 0x800C1AD4 into +0xE8 -- then stores 2 into the state byte at +1 of
 * the work record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and calls advanceFrontWorkSequence. That state byte is the value the overlay
 * dispatch at 0x800C18F0 scales by four onto its 0x800C1B18 run and the byte
 * dispatcher at 0x800C18A0 scales onto its 0x800C1B0C run, and this body's own
 * address word 0x800C1934 is entry 3 of that 0x800C1B0C run and entry 0 of the
 * 0x800C1B18 run; those two stored table words are its only in-image
 * references, so no jal names it and the overlay's two dispatchers reach it
 * through them. The body is instruction-for-instruction identical to the
 * already-exact sibling publisher at 0x800C1848 of this payload, differing only
 * in the three addresses it installs. Both prologue and return path place the
 * boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepData2, Boss03016StepHandler,
                                   &D_800C1AC0, dispatchIndexTable2,
                                   &D_800C1AD4, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss031/13 */
typedef void (*Boss03113StepHandler)(u8 index);

/* This payload's last data row: the 0x68-byte `textbin` run the Splat layout
 * keeps from 0x800C1AB8 to the end of the segment at 0x800C1B20. This function
 * publishes the row base into the work record. */
extern u8 stepDispatchTable; /* @source 0x800C1AB8 @kind data */

/* Word +0x0C of that same row, the halfword run the work record keeps beside it
 * and not a row boundary, so it is declared at its own address rather than as a
 * second row. The dispatcher source names the row interior at 0x800C1ACC and
 * 0x800C1B14 the same way. */
extern u8 D_800C1AC4; /* @source 0x800C1AC4 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its overlays read back to install their step handler and data. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed handler dispatcher: the C source that defines it
 * carries 0x800C1978 as its origin, and the field this function writes holds
 * the address it publishes. */
void callIndexedHandler(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup, reached here through one jal at 0x800C1888. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine. Loads the current
 * enemy work record from 0x801EB4E8 and publishes three words into it: the data
 * row pointer 0x800C1AB8 into +0xEC, the byte-indexed handler dispatcher
 * 0x800C1978 into +0xE4 and the in-row data word 0x800C1AC4 into +0xE8. It then
 * loads the work record the main program publishes at the scratchpad pointer
 * cell 0x1F800044, stores 2 into that record's state byte at offset 1 and calls
 * advanceFrontWorkSequence. That state byte is the value this overlay's entry dispatcher at
 * 0x800C1804 scales by four against its eighteen-word handler run at 0x800C1ACC,
 * whose entry 0 is this function, so writing 2 moves the next dispatch to the
 * main-program handler 0x801E35D8 instead of re-entering this installer. No
 * jal names 0x800C1848 and the run word at 0x800C1ACC is its only in-image
 * reference, so the overlay entry dispatcher reaches it and the entry takes no
 * arguments.
 *
 * Byte evidence: the 0x58-byte span compares equal word for word with the
 * already-exact installer publishWorkStepHandlerAndDataThenSetStateTo2BossBoss00216_800C1848
 * at the same address of BIN/BOSS/BOSS002.EMI#16 except three `addiu` %lo
 * immediates - the two published data pointers, 0x1F9C there against 0x1AB8 here
 * and 0x1FAC there against 0x1AC4 here, and the dispatcher, 0x19C8 there against
 * 0x1978 here - so the statement order, operand forms and declaration style
 * follow that seed while every literal is written from these bytes. Both
 * prologue and return path place the boundary, and a search of every payload
 * under out/binaries for this 22-word body finds no byte-identical copy, so the
 * seat is sole evidence and no clone applies.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepHandler, Boss03113StepHandler,
                                   &stepDispatchTable, callIndexedHandler,
                                   &D_800C1AC4, SPAD_PTR_SLOT(u8, 0x44u))

/* @target emi/boss/boss033/16 */
typedef void (*Boss03316StepHandler)(u8 index);

/* The two data pointers this publisher installs come from this payload's
 * 0x800C2744 `textbin` row, the 0x94 bytes the reviewed Splat layout places at
 * 0x800C2744 through 0x800C27D7. 0x800C2744 is that row's own label;
 * 0x800C2750 is its +0xC word, inside the row and not a row boundary, so it is
 * referenced as its own data symbol rather than as a row start. That word is the
 * halfword pair effect table the byte-1 handler at 0x800C1A58 reads back from
 * work record offset 0xE8. */
extern u8 resourceStepData; /* @source 0x800C2744 @kind data */
extern u8 D_800C2750; /* @source 0x800C2750 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and the battle overlays read back; this publisher writes its three handler
 * words. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Scratchpad work-object pointer cell: the battle code publishes the scratch
 * work record here, and its byte at +1 is the dispatch state the overlay entry
 * dispatcher callStateTable275Boss reads. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* This payload's byte-indexed handler dispatcher at 0x800C1CA4: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C27A0
 * handler run. */
void callIndexedHandler(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: publishes three
 * words into the current enemy work record loaded from 0x801EB4E8 -- the data
 * row pointer 0x800C2744 into +0xEC, the handler dispatcher
 * callIndexedHandler into +0xE4 and the data pointer
 * 0x800C2750 (0x800C2744 + 0xC, inside that same row) into +0xE8 -- then stores
 * 2 into the state byte at +1 of the work record the main program publishes at
 * the scratchpad pointer cell 0x1F800044 and calls advanceFrontWorkSequence. That state
 * byte is the value callStateTable275Boss indexes
 * its code-pointer run by, and this function is that run's entry 0 (the word at
 * 0x800C275C), so writing 2 selects its third entry, 0x801E35D8, instead of
 * re-entering this installer; no jal reaches it and that table word is its only
 * in-image reference, so the overlay entry calls it. The state byte store fills
 * the call's delay slot and the 0x18-byte frame only keeps $ra at 0x10.
 * The three stored addresses are the only difference from the publisher at
 * 0x800C1848 of BIN/BOSS/BOSS028.EMI#16, BIN/BOSS/BOSS015.EMI#16,
 * BIN/BOSS/BOSS002.EMI#16 and BIN/BOSS/BOSS030.EMI#16, exact siblings whose
 * 0x58-byte spans compare equal word for word except the three low immediates of
 * these pointer materializations, 0x2140/0x1AF0/0x214C, 0x199C/0x18A0/0x19A8,
 * 0x1F9C/0x19C8/0x1FAC and 0x1AB4/0x18A0/0x1ACC there; this seed copies their
 * statement order, operand forms and declaration style and writes this payload's
 * own literals. Both prologue and return path place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishStepDataBoss, Boss03316StepHandler,
                                   &resourceStepData, callIndexedHandler,
                                   &D_800C2750, scratchpadWorkPointer)

/* @target emi/boss/boss034/16 */
typedef void (*Boss03416StepHandler)(u8 index);

/* This overlay's reviewed data row at 0x800C26B8, the `textbin` row that ends
 * the segment and spans 0x800C26B8 through 0x800C277B. This function publishes
 * the row base into the work record. */
extern u8 stateStepDataTable; /* @source 0x800C26B8 @kind data */

/* Word +0x0C of that same row, the byte run 0x00 0x06 0x00 0x06 followed by
 * 0xFFFFFFFF, inside the five-word record that opens the row: not a row
 * boundary, so it is declared at its own address rather than as a second row.
 * The row's own dispatchers name the interior words 0x800C26CC, 0x800C26FC,
 * 0x800C2714 and 0x800C2730 the same way. */
extern u8 D_800C26C4; /* @source 0x800C26C4 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its overlays read back to install their step handler and data. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed handler dispatcher at 0x800C1D60: it masks its
 * argument with 0xFF, scales it by four and calls the entry of the 0x800C2730
 * handler run. */
void callIndexedHandler37(u8 index);

/* Shared main-program helper the boss archive family calls at the end of its
 * step setup, reached here through one jal at 0x800C18A0. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1860
 * @behavior Step-0 setup of this overlay's work state machine. Loads the current
 * enemy work record from 0x801EB4E8 and publishes three words into it: the data
 * row pointer 0x800C26B8 into +0xEC, the byte-indexed handler dispatcher
 * 0x800C1D60 into +0xE4 and the in-row data word 0x800C26C4 into +0xE8. It then
 * loads the work record the main program publishes at the scratchpad pointer
 * cell 0x1F800044, stores 2 into that record's state byte at offset 1 and calls
 * advanceFrontWorkSequence. That state byte is the value this overlay's byte-1 dispatcher
 * callWorkStepTable scales by four against the
 * handler run at the 0x800C26CC interior word of the same row, and that run's
 * entry 0 is this function's own address, so writing 2 moves the next dispatch
 * off this installer to 0x801E35D8, a main-program handler. No jal names
 * 0x800C1860 and the run word at 0x800C26CC is its only in-image reference, so
 * the overlay entry reaches it and the entry takes no arguments.
 *
 * Byte evidence: the 0x58-byte span compares word for word with the body at the
 * same address of BIN/BOSS/BOSS021.EMI#16 apart from three `addiu` %lo
 * immediates - the two published data pointers, 0x1CB0 there against 0x26B8
 * here and 0x1CC8 there against 0x26C4 here, and the dispatcher, 0x198C there
 * against 0x1D60 here - so the statement order, operand forms and declaration
 * style follow that seed while every literal is written from these bytes. Both
 * prologue and return path place the boundary, and a search of every payload
 * under out/binaries for this 22-word body finds no byte-identical copy, so the
 * seat is sole evidence and no clone applies.
 * @status exact
 * @match 100.00
 * @residual none
 */
DEFINE_BOSS_INDEXED_STEP_INSTALLER(publishWorkStepPair, Boss03416StepHandler,
                                   &stateStepDataTable, callIndexedHandler37,
                                   &D_800C26C4, SPAD_PTR_SLOT(u8, 0x44u))
