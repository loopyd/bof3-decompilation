#include "bof3/emi/dispatchers.h"

/* This view starts at entry 3 of the nineteen pointers at 0x801D27CC.
 * The final two pointers occupy the data span at 0x801D2810.
 * @source 0x801D27D8 @kind table
 */
extern void (*D_801D27D8[])(void);

/* @source 0x801D0EAC
 * @behavior Overlay work-state dispatcher of this payload: it loads the
 * work-object pointer published at the scratchpad pointer cell 0x1F800044
 * before it creates its frame, takes that object's unsigned byte at offset
 * +0x1 (the work byte the handler runs' entries advance), scales it by four
 * and calls that entry of the overlay handler run at 0x801D27D8 with no
 * arguments, discarding any result. That run's entry 0 is 0x801D0EF0 and its
 * entry 15 is 0x801D16BC at 0x801D2814, so work bytes 0 through 15 select this
 * dispatcher's handlers. The index is not bounded before the scaled table
 * load. It reads no other state and writes none; the 0x18-byte frame only
 * keeps $ra at 0x10 across the indirect call, and the index load's delay slot,
 * the table load's delay slot and the `jalr` delay slot all stay nops. No
 * `jal` and no word of this payload addresses 0x801D0EAC, so the overlay
 * loader outside the payload enters it. Its 68 bytes are the 17-instruction
 * dispatcher shape the exact sibling
 * callStepHandler2 (0x801D0D38) records,
 * from which it differs solely in the table-address low immediate (0x27D8
 * here against 0x27CC there, the single differing byte of the two spans).
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, callStepHandler3, D_801D27D8);
