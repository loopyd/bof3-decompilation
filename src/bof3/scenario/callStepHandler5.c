#include "bof3/emi/dispatchers.h"

/* This view starts at entry 13 of the nineteen pointers at 0x801D27CC.
 * The final two pointers occupy the data span at 0x801D2810.
 * @source 0x801D2800 @kind table
 */
extern void (*D_801D2800[])(void);

/* This span holds entries 1 through 16 of the run at 0x801D27CC.
 * @source 0x801D27D0 @kind table
 */
extern u8 workStepHandlerTable[];

/* @source 0x801D13DC
 * @behavior Overlay work-state dispatcher of this payload: it loads the
 * work-object pointer published at the scratchpad pointer cell 0x1F800044
 * before it creates its frame, takes that object's unsigned byte at offset +0x1
 * (the work byte the overlay's step handlers advance), scales it by four and
 * calls that entry of the handler run at 0x801D2800 with no arguments,
 * discarding any result. That run's entry 0 is 0x801D1420 and its entry 5 is
 * 0x801D16BC at 0x801D2814, so work bytes 0 through 5 select this dispatcher's
 * handlers; the index is not bounded before the scaled table load. It reads no
 * other state and writes none; the 0x18-byte frame only keeps $ra at 0x10 across
 * the indirect call, and the index load's delay slot, the table load's delay slot
 * and the `jalr` delay slot all stay nops. No `jal` and no word of this payload
 * addresses 0x801D13DC, so the overlay loader outside the payload enters it. Its
 * 68 bytes are the 17-instruction dispatcher shape the three exact siblings
 * callStepHandler2, ..._801D0EAC and
 * ..._801D1068 record; a span comparison against each leaves the same two
 * differing bytes at offset 0x24, the table address's low immediate (0x2800 here
 * against 0x27CC, 0x27D8 and 0x27EC there).
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callStepHandler5, D_801D2800);
