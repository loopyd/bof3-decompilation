#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell; the original materialises it with a
 * lui plus a 0x44 offset load at each re-read. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared flag bank at 0x80144ED0 in main RAM that the resident flag tester
 * testSharedFlagBit reads. */
extern u8 D_80144ED0; /* @source 0x80144ED0 @kind unknown */

/* Band-index tables of this overlay: the eight-byte coordinate pairs the two
 * spawned front-end records read, and the byte flag-id table indexed by the
 * work object's signed halfword at 0x36. */
extern u8 D_801181C0[]; /* @source 0x801181C0 @kind data */
extern u8 D_801181C4[]; /* @source 0x801181C4 @kind data */
extern u8 D_801181D0[]; /* @source 0x801181D0 @kind data */

/* Front-end record table at 0x80143FC8 - 0x74 bytes per record. Its occupancy
 * byte is at +0, the handler selector at +5, the record kind at +6 and the
 * position triple at +0x34/+0x38/+0x3C. */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind bss */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD @kind unknown */
extern u8 D_80143FCE[]; /* @source 0x80143FCE @kind unknown */
extern u8 effectGridXCoordinates[]; /* @source 0x80143FFC @kind unknown */
extern u8 effectGridYCoordinates[]; /* @source 0x80144000 @kind unknown */
extern u8 effectRowGridSamples[]; /* @source 0x80144004 @kind unknown */

s32 testSharedFlagBit(u32 bank, s32 flag); /* @source 0x8015B5D4 */
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */
u8 findFreeRecord(void); /* @source 0x8019601C */
extern void renderShadedBandQuads(s32 shade, s32 arg1); /* @source 0x80117E78 */

/* @source 0x80117C58
 * @behavior Overlay step handler of the thirteen in-image pointers the Splat
 * textbin row workStepHandlers places: it reads the signed band halfword at
 * work-object offset 0x36, looks its flag id up in D_801181D0 and probes that
 * flag of the shared bank 0x80144ED0 through testSharedFlagBit. When the flag
 * reports set it queues sound cue 0x20A through queueFrontendCue and claims two
 * front-end records through findFreeRecord: the first takes occupancy +0 = 1,
 * handler selector +5 = 0x6E and the coordinate pair at +0x34/+0x38 from the
 * eight-byte table entry D_801181C0/D_801181C4 indexed by the work halfword at
 * 0x36 with +0x3C = 0x07800000; the second takes occupancy +0 = 1, handler
 * selector +5 = 0x6D and kind byte +6 = the low byte of the work halfword at
 * 0x36. A full table (allocator answer 0xFF) leaves that row untouched. The
 * taken path then clears work-object countdown byte +9, increments the
 * work-record dispatch byte +2, and every path ends by running the overlay
 * band draw renderShadedBandQuads(0x80, 0). The pointer cell is re-read
 * around the calls, the 0x18-byte frame only keeps $ra and $s0 across the
 * calls, and the taken path's 0x80 argument is already materialised in the
 * probe branch's delay slot. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSpawnBandRecords(void) {
  u8 *work;
  s32 index;

  if (testSharedFlagBit((u32)&D_80144ED0,
                    D_801181D0[*(s16 *)(scratchpadWorkPointer + 0x36)]) != 0) {
    queueFrontendCue(0x20A);

    index = findFreeRecord() & 0xFF;
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74u] = 1u;
      frontEntryHandlerState[(u32)index * 0x74u] = 0x6Eu;
      work = scratchpadWorkPointer;
      *(u32 *)(effectGridXCoordinates + (u32)index * 0x74u) =
          *(u32 *)(D_801181C0 + (u32)*(s16 *)(work + 0x36) * 8u);
      *(u32 *)(effectGridYCoordinates + (u32)index * 0x74u) =
          *(u32 *)(D_801181C4 + (u32)*(s16 *)(work + 0x36) * 8u);
      *(u32 *)(effectRowGridSamples + (u32)index * 0x74u) = 0x07800000u;
    }

    index = findFreeRecord() & 0xFF;
    if (index != 0xFF) {
      recordTable[(u32)index * 0x74u] = 1u;
      frontEntryHandlerState[(u32)index * 0x74u] = 0x6Du;
      D_80143FCE[(u32)index * 0x74u] =
          *(u16 *)(scratchpadWorkPointer + 0x36);
    }

    scratchpadWorkPointer[9] = 0;
    scratchpadWorkPointer[2] = scratchpadWorkPointer[2] + 1;
  }

  renderShadedBandQuads(0x80, 0);
}
