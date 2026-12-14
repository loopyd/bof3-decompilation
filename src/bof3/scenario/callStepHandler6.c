#include "bof3/emi/dispatchers.h"

extern void (*workStepHandlerTail[])(void); /* @source 0x801D2810 @kind table */

/* This view starts at entry 16 of the nineteen pointers at 0x801D27CC.
 * The final two pointers occupy the data span at 0x801D2810.
 * @source 0x801D280C @kind table
 */
extern void (*D_801D280C[])(void);

/* @source 0x801D1588
 * @behavior Overlay work-state dispatcher of this payload: it loads the
 * work-object pointer published at the scratchpad pointer cell 0x1F800044
 * before it creates its frame, takes that object's unsigned byte at offset +0x1
 * (the work byte the handler runs' entries advance), scales it by four and calls
 * that entry of the handler run at 0x801D280C with no arguments, discarding any
 * result. In-payload entries 0 through 2 of that run are 0x801D15CC, 0x801D1614
 * and 0x801D16BC at 0x801D2814, so work bytes 0 through 2 select this
 * dispatcher's handlers; the index is not bounded before the scaled load, so a
 * larger work byte reads past the end of the payload. It reads no other state
 * and writes none; the 0x18-byte frame only keeps $ra at 0x10 across the
 * indirect call, and the index load's delay slot, the table load's delay slot
 * and the `jalr` delay slot all stay nops. No `jal` and no word of this payload
 * addresses 0x801D1588, so the overlay loader outside the payload enters it. Its
 * 68 bytes are the 17-instruction dispatcher shape the four exact siblings
 * callStepHandler2, ..._801D0EAC,
 * ..._801D1068 and ..._801D13DC record; a span comparison against each leaves
 * the same two differing bytes at offset 0x24, the table address's low immediate
 * (0x280C here against 0x27CC, 0x27D8, 0x27EC and 0x2800 there).
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callStepHandler6, D_801D280C);
