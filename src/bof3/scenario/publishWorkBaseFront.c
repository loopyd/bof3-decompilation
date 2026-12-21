#include "bof3/bof3.h"

/* The textbin run this overlay indexes; its row needs a tagged declaration. */
extern u8 tableHandlerPointers[]; /* @source 0x801FD5A8 @kind table */

/* The shared work base published as the scratchpad cursor.
 * @source 0x80145E90 @kind unknown
 */
extern u8 partyWorkRecordTable[];
/* Scratchpad work-object pointer cell; the original re-materialises its
 * address for every access, so it keeps the symbol form.
 * @source 0x1F800044 @kind data
 */
extern u8 *D_1F800044;
/* Front-end record table and the field bases of its 0x74-byte rows: the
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
/* Shared selector byte this overlay reads as the 0x801FD5C0 table index.
 * @source 0x80144F5A @kind unknown
 */
extern u8 D_80144F5A;
/* Overlay-local byte table inside the tableHandlerPointers textbin run.
 * @source 0x801FD5C0 @kind table
 */
extern u8 D_801FD5C0[];

u8 findFreeRecord(void); /* @source 0x8019601C */

/* @source 0x801FC8A0
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad cursor
 * at 0x1F800044, stores the front-end record index returned by findFreeRecord
 * into that base's byte 0x0B and, unless that byte reads 0xFF, seeds the
 * 0x74-byte front-end record it selects at 0x80143FC8: record byte 0x00 = 1,
 * byte 0x05 = 6, byte 0x06 = the argument's value plus 0x70 truncated to a byte,
 * word 0x0C = 0, word 0x10 = the zero-extended byte D_801FD5C0[D_80144F5A] and
 * the halfwords at 0x2E/0x30 copied from the work base at the same offsets.
 * Nothing is returned. No in-image jal targets this body and no word of the
 * payload holds its address, so the single argument's role stays structural;
 * its 0x18-byte frame only keeps $ra and $s0, which holds that argument.
 *
 * Shape notes from the original bytes: the first three record stores re-read
 * work byte 0x0B through the cursor cell, so each addresses the cell directly,
 * while the last four share one cursor load in $a1, kept here as a single local
 * pointer, and only byte 0x0B is re-read through it. The argument is copied to
 * $s0 in the findFreeRecord delay slot because it is not used until the third
 * store. The scratchpad cell keeps its named symbol form, the spelling the
 * exact scena02 sibling published for this same body, where its metadata
 * measured the constant-address alternative folding into one saved register
 * and changing the frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishWorkBaseFront(u8 arg0) {
  u8 *work;

  D_1F800044 = partyWorkRecordTable;
  D_1F800044[0x0B] = findFreeRecord();

  if (D_1F800044[0x0B] != 0xFFu) {
    recordTable[(u32)D_1F800044[0x0B] * 0x74u] = 1u;
    frontEntryHandlerState[(u32)D_1F800044[0x0B] * 0x74u] = 6u;
    D_80143FCE[(u32)D_1F800044[0x0B] * 0x74u] = (u8)(arg0 + 0x70u);

    work = D_1F800044;
    *(u32 *)(frontEntryStepTable + (u32)work[0x0B] * 0x74u) = 0u;
    *(u32 *)(entryPositionYTable + (u32)work[0x0B] * 0x74u) = D_801FD5C0[D_80144F5A];
    *(u16 *)(D_80143FF6 + (u32)work[0x0B] * 0x74u) = *(u16 *)(work + 0x2E);
    *(u16 *)(D_80143FF8 + (u32)work[0x0B] * 0x74u) = *(u16 *)(work + 0x30);
  }
}
