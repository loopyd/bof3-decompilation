#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind data */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD @kind data */
extern u8 D_80143FD3[]; /* @source 0x80143FD3 @kind data */
extern u8 pendingRequestActiveState; /* @source 0x80146260 @kind data */
extern u16 D_8014625A; /* @source 0x8014625A @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */
extern s32 renderPairXState; /* @source 0x80149308 @kind data */
extern s32 D_8014930C; /* @source 0x8014930C @kind data */
extern u8 orderTableIndexState; /* @source 0x8014933E @kind data */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */
extern u8 D_801FE608[]; /* @source 0x801FE608 @kind data */
extern u8 D_801FE60A[]; /* @source 0x801FE60A @kind data */
extern u8 D_801FE60C[]; /* @source 0x801FE60C @kind data */
extern u8 D_801FE60E[]; /* @source 0x801FE60E @kind data */
extern u8 D_801FE611[]; /* @source 0x801FE611 @kind data */

void startFrontendSession(void); /* @source 0x8015C088 @kind function */
s32 findFreeRecord(void);
void func_80153DE8(void);
void func_801BE1B0(s32 arg0);
void func_801BFE34(s32 arg0, s32 arg1, s32 arg2);

/* @source 0x801FA6BC
 * @behavior Selects one record of the shared 0x80143F00 stage table from the
 * selector passed in $a0, marks the 0x74-byte row at recordTable as active and
 * seeds its flag byte at frontEntryHandlerState with 0x89 and its selector byte at
 * D_80143FD3 with the argument, unless the index read through findFreeRecord
 * equals 0xFF. It also sets g_ScenarioProgress to 1 after startFrontendSession. In
 * every path it takes the tenth-byte-stride record at D_801FE608 selected by
 * the argument low byte and copies its signed halfwords at offsets 0, 2, 4
 * and 6 shifted left eight into renderPairXState, D_8014930C and the two arguments
 * of func_801BFE34, clearing bit 4 of D_8014625A and passing the record's
 * byte at offset 9 as the third argument. It calls func_80153DE8, zeroes
 * pendingRequestActiveState, calls func_801BE1B0(0), sets orderTableIndexState to 4, D_80146874 to 2
 * and clears D_80146875. It takes one selector argument, returns nothing and
 * its 0x20-byte frame keeps $ra and $s0-$s1 across the calls.
 *
 * Evidence: the selector argument is passed as a small constant by the
 * in-payload callers in the 0x801F9CFC handler (0x801FA6BC calls with 0, 7,
 * and other stage selectors), the 0x74-byte stride matches the exact sibling
 * claimEndPointerReset (0x801F7A5C style table walk) and audioFxObjectRows
 * table layout, and the tenth-byte table stride and offset-9 byte match the
 * seven loads at D_801FE608-0x801FE611. The frame layout leaves no locals
 * beyond the saved registers.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801FA6BC is one declared row ending at the next
 * declared entry 0x801FA854; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectStageRecordState(s32 arg0) {
  u8 result;
  u32 offset;
  s32 argA;
  s32 argB;

  startFrontendSession();
  g_ScenarioProgress = 1;
  result = findFreeRecord();
  D_801FE748 = result;
  if (result != 0xFF) {
    recordTable[result * 0x74] = 1;
    frontEntryHandlerState[D_801FE748 * 0x74] = 0x89;
    D_80143FD3[D_801FE748 * 0x74] = arg0;
  }
  offset = (u32)(arg0 & 0xFF) * 0xA;
  renderPairXState = *(s16*)(D_801FE608 + offset) << 8;
  D_8014930C = *(s16*)(D_801FE60A + offset) << 8;
  func_80153DE8();
  pendingRequestActiveState = 0;
  func_801BE1B0(0);
  argA = *(s16*)(D_801FE60C + offset) << 8;
  argB = *(s16*)(D_801FE60E + offset) << 8;
  D_8014625A &= 0xFFEF;
  func_801BFE34(argA, argB, D_801FE611[offset]);
  orderTableIndexState = 4;
  D_80146874 = 2;
  D_80146875 = 0;
}
