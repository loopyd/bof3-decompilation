#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u16 D_80145AA4; /* @source 0x80145AA4 @kind data */
extern u8 entryStateTable[]; /* @source 0x80143FC9 @kind table */
extern u8 D_80143FD3[]; /* @source 0x80143FD3 @kind table */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */
extern u8 D_801FE610[]; /* @source 0x801FE610 @kind table */
extern u8 D_801FE611[]; /* @source 0x801FE611 @kind table */
extern u16 frontStepCountdownState; /* @source 0x80146876 @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */

void func_801C7A54(s32 arg0);
void releaseFrontendOverlay(void);
void setSharedFlagBit(u32 arg0, s32 arg1);

/* @source 0x801FADFC
 * @behavior Primary-state handler of this overlay: the dispatcher
 * callProgressHandler5 runs it as entry 2 of the seven-word handler table at
 * 0x801FE678, and it steps the shared secondary sub-state byte D_80146875
 * through the overlay second entry chain, selecting the arm from the 6-slot
 * jump table the payload keeps at 0x801F6C6C. Sub-state 0 waits for the shared
 * halfword D_80145AA4 to clear and then publishes 2 in g_ScenarioProgress and
 * advances to substate 1; sub-state 1 waits for progress 3, writes 2 into the
 * record of the 0x74-byte-stride table entryStateTable that the payload byte
 * D_801FE748 selects and advances to substate 2; sub-state 3 hands the
 * D_801FE611 byte of the record selected by D_80143FD3 to func_801C7A54, sets
 * the shared halfword frontStepCountdownState to 0x78 and advances to substate 4; sub-state
 * 5 runs releaseFrontendOverlay, hands D_8014686C and the D_801FE610 byte of the record
 * selected by D_80143FD3 to setSharedFlagBit and clears g_ScenarioProgress,
 * D_80146874 and D_80146875. Slots 2 and 4 return untouched and the body takes
 * no arguments and returns nothing; its 0x18-byte frame keeps only $ra. The
 * jump table is placed by this target matching section-placement row for the
 * .rodata section at 0x801F6C6C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary2ChainSteps(void) {
  switch (D_80146875) {
  case 0:
    if (D_80145AA4 != 0) {
      g_ScenarioProgress = 2;
      D_80146875 = 1;
    }
    return;
  case 1:
    if (g_ScenarioProgress == 3) {
      entryStateTable[(u32)D_801FE748 * 0x74u] = 2;
      D_80146875 = 2;
    }
    return;
  case 2:
    return;
  case 3:
    func_801C7A54(D_801FE611[D_80143FD3[(u32)D_801FE748 * 0x74u] * 0xA]);
    frontStepCountdownState = 0x78;
    D_80146875 = 4;
    return;
  case 4:
    return;
  case 5:
    releaseFrontendOverlay();
    setSharedFlagBit(D_8014686C,
                  D_801FE610[D_80143FD3[(u32)D_801FE748 * 0x74u] * 0xA]);
    g_ScenarioProgress = 0;
    D_80146874 = 0;
    D_80146875 = 0;
    return;
  }
}
