#include "bof3/bof3.h"

extern int rand(void);

/* Shared overlay state byte of the main executable, outside this overlay's
 * payload. Splat binds it through this target's generated undefined-syms map,
 * so no target-map row is needed. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Work record published through the scratchpad pointer cell 0x1F800044. The
 * target map already binds that cell, so this source reuses its name. */
extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind data */

/* Shared work-area reset helper of the shared etc/game payload, outside this
 * payload; this target's map binds it as stateClearWorkHead. */
extern void stateClearWorkHead(void); /* @source 0x80196070 */

/* Record allocator of the shared main executable: answers the index of the
 * next free 0x74-byte row of the front-end record table at 0x80143FC8, or
 * 0xFF when every row is occupied. This target's generated map binds it under
 * its raw name. */
extern u8 findFreeRecord(void); /* @source 0x8019601C */

/* Row fields of the shared 0x74-byte-stride front-end record table at
 * 0x80143FC8. The original re-materialises the table base and adds the scaled
 * row offset separately for every store, so each field keeps its own address
 * symbol. */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind unknown */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD @kind unknown */
extern u8 entryStateTable[]; /* @source 0x80143FC9 @kind unknown */
extern u8 D_80143FCA[]; /* @source 0x80143FCA @kind unknown */
extern u8 effectGridXCoordinates[]; /* @source 0x80143FFC @kind unknown */
extern u8 effectGridYCoordinates[]; /* @source 0x80144000 @kind unknown */

/* Overlay position-pair table at 0x801F4614: eight 4-byte entries of two
 * unsigned halfwords each, indexed by work record byte 0x0B. */
typedef struct Area11913PositionPair {
  u16 first;
  u16 second;
} Area11913PositionPair;

extern Area11913PositionPair D_801F4614[]; /* @source 0x801F4614 @kind table */

/* @source 0x801F3B98
 * @behavior Second entry of the two-entry byte-2 handler table at 0x801F460C,
 *           which the dispatcher callStateTable460World indexes with the work
 *           record state byte at offset 0x02. When the shared overlay state
 *           byte overlayDrawMode reads zero it calls the shared work-area reset
 *           helper stateClearWorkHead; otherwise it decrements the work
 *           record countdown byte at offset 0x09 through the scratchpad pointer
 *           cell 0x1F800044. Once that countdown reads zero it claims a record
 *           of the shared 0x74-byte-stride front-end table at 0x80143FC8
 *           through the allocator findFreeRecord, masks the answer to a byte
 *           and, unless the index is 0xFF, seeds the row: byte +0 takes 1, byte
 *           +5 takes 0x18, byte +1 takes 0x58 and byte +2 takes 0. It then
 *           copies the two unsigned halfwords of the overlay position-pair
 *           table entry D_801F4614[work byte 0x0B], each shifted left twelve,
 *           into the row words at +0x34 and +0x38, re-reads the work cell once
 *           for the countdown rearm and once for the position step, stores
 *           (rand() & 0xF) + 0x14 into work byte 0x09 and advances work byte
 *           0x0B modulo eight. Takes no arguments and returns nothing; the
 *           0x18-byte frame only keeps the return address at 0x10 across the
 *           calls.
 *
 *           Shape evidence, not clone proof: a payload scan of all 398 blobs
 *           under out/binaries with the jal/j immediates masked in both byte
 *           orders finds only this payload's own offset 0xF98, so the clone
 *           lever has no representative. The field-store spelling and the
 *           allocator claim block follow the family's exact lifts
 *           stateClaimFrontRecord, claimEndRowLower and claimPeriodicRecord;
 *           this body's own stored literals and pair table come from its
 *           original bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownSeedRecord(void) {
  u8* work;
  u8 index;
  u32 row;

  if (overlayDrawMode == 0) {
    stateClearWorkHead();
    return;
  }
  scratchpadWorkRecord[0x09] -= 1;
  if (scratchpadWorkRecord[0x09] == 0) {
    index = findFreeRecord();
    if (index != 0xFF) {
      row = (u32)index * 0x74u;
      recordTable[row] = 1u;
      frontEntryHandlerState[row] = 0x18u;
      entryStateTable[row] = 0x58u;
      D_80143FCA[row] = 0u;
      work = scratchpadWorkRecord;
      *(u32*)(effectGridXCoordinates + row) = (u32)D_801F4614[work[0x0B]].first << 12;
      *(u32*)(effectGridYCoordinates + row) = (u32)D_801F4614[work[0x0B]].second << 12;
      scratchpadWorkRecord[0x09] = (rand() & 0xF) + 0x14;
      scratchpadWorkRecord[0x0B] = (scratchpadWorkRecord[0x0B] + 1) & 7;
    }
  }
}
