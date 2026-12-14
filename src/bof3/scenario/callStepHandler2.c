#include "bof3/emi/dispatchers.h"

/* This dispatcher indexes 19 handlers from 0x801D27CC through 0x801D2814.
 * The first pointer selects stateArmCountdown at 0x801D0D7C. It follows
 * the separate three-pointer table at 0x801D27C0. The remaining pointers
 * start at the workStepHandlerTable boundary at 0x801D27D0.
 * @source 0x801D27CC @kind table
 */
extern void (*D_801D27CC[])(void);

/* @source 0x801D0D38
 * @behavior Overlay work-state dispatcher of this payload: it loads the
 * work-object pointer published at the scratchpad pointer cell 0x1F800044
 * before it creates its frame, takes that object's unsigned byte at offset
 * +0x1 (the work byte the handler table's entries advance), scales it by four
 * and calls that entry of the overlay's work-state handler run at 0x801D27CC
 * with no arguments, discarding any result. The table's entry 0 is 0x801D0D7C
 * and its entry 18 is 0x801D16BC, so work bytes 0 through 18 select the
 * overlay's step handlers. It reads no other state and writes none; the
 * 0x18-byte frame only keeps $ra at 0x10 across the indirect call, and the
 * index load's delay slot, the table load's delay slot and the `jalr` delay
 * slot all stay nops. No `jal` and no word of this payload addresses
 * 0x801D0D38, so the overlay loader outside the payload enters it; nothing in
 * the payload binds it to a pointer run. Its 68 bytes are the 17-instruction
 * dispatcher shape that the exact siblings
 * dispatchWorkByte1HandlerScenarioScena0300_801F6E70 (0x801F6E70) and
 * dispatchWorkByte1HandlerScenarioScena0700_801F6DCC (0x801F6DCC) record, which
 * differ from it only in the table-address immediate.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callStepHandler2, D_801D27CC);
