#include "bof3/bof3.h"

/* The shared work base the original publishes as the scratchpad cursor.
 * @source 0x80145E90 @kind unknown
 */
extern u8 partyWorkRecordTable[];
/* This target's scratchpad work-object pointer cell. Kept in its named symbol
 * form so every access re-materialises the cell address, as the original does.
 * @source 0x1F800044 @kind unknown
 */
extern u8* workObjectPointer;
/* Front-end record table base and the field bases of its 0x74-byte rows: the
 * original re-materialises `lui at,0x8014` for every store, so each field is
 * addressed as its own absolute symbol rather than through one struct base.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind unknown */
extern u8 frontEntryHandlerState[];
/* @source 0x80143FCE @kind unknown */
extern u8 D_80143FCE[];
/* @source 0x80143FD4 @kind unknown */
extern u8 frontEntryStepTable[];
/* @source 0x80143FD8 @kind unknown */
extern u8 entryPositionYTable[];
/* @source 0x80143FF6 @kind unknown */
extern u8 D_80143FF6[];
/* @source 0x80143FF8 @kind unknown */
extern u8 D_80143FF8[];
/* Shared selector byte this overlay reads as the 0x801FE280 table index.
 * @source 0x80144F5A @kind unknown
 */
extern u8 D_80144F5A;
/* Byte table that follows this overlay's 0x801FE26C handler table and is
 * indexed by the shared selector byte.
 * @source 0x801FE280 @kind table
 */
extern u8 D_801FE280[];

u8 findFreeRecord(void);

/* @source 0x801FD28C
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad cursor
 * at 0x1F800044, stores the front-end record index returned by findFreeRecord
 * into that base's byte 0x0B and, unless that byte reads 0xFF, seeds the
 * 0x74-byte front-end record it selects at 0x80143FC8: record byte 0x00 = 1,
 * byte 0x05 = 6, byte 0x06 = the caller's value plus 0x70 truncated to a byte,
 * word 0x0C = 0, word 0x10 = the byte D_801FE280[D_80144F5A] and the halfwords
 * at 0x2E/0x30 copied from the work base at the same offsets. Nothing is
 * returned. The two callers inside func_801FBF30 pass 0x92 (0x801FC17C) and
 * 0x93 (0x801FC1C0) and ignore the result.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the record writes re-read work byte
 * 0x0B after every store, so the first three seed statements address the
 * scratchpad cursor cell directly. The last four seed statements share one
 * cursor load in $a1, which the source keeps as a single local pointer, and
 * only the byte 0x0B is re-read through it. The parameter is copied to $s0 in
 * the findFreeRecord delay slot because it is not used until the third store.
 * The cursor cell needs its named symbol form: a bare scratchpad constant is
 * CSE'd into one register instead of the per-access `lui 0x1f80` the original
 * emits. This body is instruction-identical to the exact scena02/00 function
 * at 0x801FCD14 (publishWorkBaseAndSeedFrontEndRecordScenarioScena0200_801FCD14),
 * which differs only in the table displacement (0xE26C there, 0xE280 here), so
 * it is sibling shape evidence and not a clone candidate.
 */
void publishBaseSeedEnd(u8 step) {
  u8* work;

  workObjectPointer = partyWorkRecordTable;
  workObjectPointer[0x0B] = findFreeRecord();

  if (workObjectPointer[0x0B] != 0xFFu) {
    recordTable[(u32)workObjectPointer[0x0B] * 0x74u] = 1u;
    frontEntryHandlerState[(u32)workObjectPointer[0x0B] * 0x74u] = 6u;
    D_80143FCE[(u32)workObjectPointer[0x0B] * 0x74u] = (u8)(step + 0x70u);

    work = workObjectPointer;
    *(u32*)(frontEntryStepTable + (u32)work[0x0B] * 0x74u) = 0u;
    *(u32*)(entryPositionYTable + (u32)work[0x0B] * 0x74u) = D_801FE280[D_80144F5A];
    *(u16*)(D_80143FF6 + (u32)work[0x0B] * 0x74u) = *(u16*)(work + 0x2E);
    *(u16*)(D_80143FF8 + (u32)work[0x0B] * 0x74u) = *(u16*)(work + 0x30);
  }
}
