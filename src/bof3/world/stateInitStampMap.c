#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern volatile u8* stateWorkCursor;
/* @source 0x8014496D @kind unknown */
extern u8 stampGateRecordId;
/* @source 0x80146871 @kind unknown */
extern u8 sharedFrontFlagState;
/* @source 0x80104000 @kind unknown */
extern u8 stampRowStride;
/* @source 0x8014931C @kind unknown */
extern u32 stampMapBase;
/* @source 0x801F4DE0 @kind data */
extern const u8 D_801F4DE0[][4];

/* @source 0x80196070 */
extern void stateClearWorkHead(void);
/* @source 0x8019A194 */
extern u8 func_8019A194(void);
/* @source 0x8014DD3C */
extern void applyMainLookupRecord(u16 entry); /* @source 0x8014DD3C @kind data */
/* @source 0x8014D6B8 */
extern void selectActiveWorkSequence(u32 flag);

/* @source 0x801F4648
 * @behavior If byte 0x8014496D is 9 or bit 0 of byte 0x80146871 is set,
 * calls 0x80196070 and returns. Otherwise calls 0x8019A194, applies lookup
 * entry 0x205, clears work bytes 0x48, 0x24, 0x2A and 0x5D through 0x5F,
 * then writes 0xA0 to the map byte selected by the column and row in table
 * 0x801F4DE0 indexed by work byte 0x0B. Calls 0x8014D6B8 with 0 and sets
 * work state byte 1 to 1. The work pointer is reloaded for each store.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitStampMap(void) {
  u8 index;

  if (stampGateRecordId == 9 || (sharedFrontFlagState & 1) != 0) {
    stateClearWorkHead();
    return;
  }

  func_8019A194();
  applyMainLookupRecord(0x205);
  stateWorkCursor[0x48] = 0;
  FIELD_REF(u8, stateWorkCursor, 0x24u) = 0;
  FIELD_REF(u8, stateWorkCursor, 0x2Au) = 0;
  FIELD_REF(u8, stateWorkCursor, 0x5Du) = 0;
  FIELD_REF(u8, stateWorkCursor, 0x5Eu) = 0;
  FIELD_REF(u8, stateWorkCursor, 0x5Fu) = 0;

  index = stateWorkCursor[0x0B];
  *(u8*)(stampMapBase + D_801F4DE0[index][1] * stampRowStride +
         D_801F4DE0[index][0]) = 0xA0;

  selectActiveWorkSequence(0);
  FIELD_REF(u8, stateWorkCursor, 0x01u) = 1;
}
