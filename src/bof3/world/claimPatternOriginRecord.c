#include "bof3/bof3.h"

/* Shared front-end record table of the main executable: 0x74-byte rows based at
 * 0x80143FC8. This body only takes a row base and copies the fixed work block
 * into it, so the base stays an address-anchored byte array.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];

/* Shared work block of the main executable that this handler copies whole
 * into the claimed front-end row. The 0x74-byte block begins at 0x801469B8;
 * the three word cells below are the same block's +0x34, +0x38 and +0x3C
 * words, which the body copies again after the block copy.
 * @source 0x801469B8 @kind data
 */
extern u8 D_801469B8[];
/* @source 0x801469EC @kind data */
extern s32 workPointXState;
/* @source 0x801469F0 @kind data */
extern s32 workPointYState;
/* @source 0x801469F4 @kind data */
extern s32 D_801469F4;

/* Scratchpad work-record pointer cell the body reads around the two shared
 * calls and advances at the end. The target map binds this name at the cell.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Origin halfword pair of this target's own payload header at 0x801F43B8,
 * immediately before the work-byte-1 handler table at 0x801F43C0. The pair
 * also feeds the sibling grid emitter, so the body seeds the claimed row's
 * halfwords 0x2E and 0x30 from it.
 * @source 0x801F43B8 @kind data
 */
extern u16 patternGridData;
/* @source 0x801F43BA @kind data */
extern u16 D_801F43BA;

/* Front-end record block: the 0x74-byte row this body copies whole from the
 * fixed work block at 0x801469B8. The cast form tells the compiler the row is
 * word aligned, which is what the original word copy shows. */
typedef struct FrontEndRecordBlock {
  u32 words[0x1D];
} FrontEndRecordBlock;

/* Shared front-end record allocator: it answers the unsigned byte index of a
 * free 0x74-byte row at 0x80143FC8, or 0xFF when every row is occupied. */
extern u8 findFreeRecord(void); /* @source 0x8019601C */

/* Shared main-executable seed helper: the body passes the fixed
 * 0x340/0x100/0x80/0x100 tuple and ignores the answer. */
extern void clearRenderRect(s16 x, s16 y, s16 w, s16 h); /* @source 0x8014E564 */

/* Shared no-argument service of the main executable, called once between the
 * publish and the reset helper with no result read. */
extern void func_8014D290(void);

/* Resident reset helper of the main executable, called with no arguments and
 * no result read. This target's map binds the name at 0x80196070. */
extern void stateClearWorkHead(void);

/* @source 0x801F2E28
 * @behavior Step 0 of the work-byte-1 handler run at 0x801F43D0, reached
 *           through that table alone and taking no arguments. It asks the
 *           shared front-end allocator findFreeRecord for a row index and,
 *           unless the answer is 0xFF, forms the 0x74-byte row at
 *           0x80143FC8 + index * 0x74, calls clearRenderRect with
 *           0x340/0x100/0x80/0x100, copies the whole 0x74-byte shared work
 *           block at 0x801469B8 into the row, marks the row occupancy byte 0
 *           with 1, copies the block's word cells at 0x801469EC/0x801469F0/
 *           0x801469F4 again into row words 0x34/0x38/0x3C, seeds row
 *           halfwords 0x2E/0x30 from this overlay's origin pair at
 *           0x801F43B8/0x801F43BA and sets bits 0x88 of row byte 0x24. It then
 *           publishes the fresh row through the scratchpad cell, runs
 *           func_8014D290 and the reset helper stateClearWorkHead while the
 *           fresh row is the published one, restores the previous published
 *           pointer and arms that object's countdown byte 0x09 with 2. Either
 *           way it finally reads the cell back and increments work byte 0x01,
 *           the byte the work-byte-1 dispatcher table indexes. The 0x20-byte
 *           frame keeps $ra and the two saved registers across the calls;
 *           pointers are reloaded around the cell stores because the stores
 *           may overwrite the cell.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimPatternOriginRecord(
    void) {
  u8* record;
  u8* previous;
  u8 index;
  u16 originY;

  index = findFreeRecord();
  if (index != 0xFFu) {
    record = recordTable + (u32)index * 0x74u;
    clearRenderRect(0x340, 0x100, 0x80, 0x100);

    *(FrontEndRecordBlock*)record = *(FrontEndRecordBlock*)D_801469B8;
    record[0] = 1;
    *(s32*)(record + 0x34) = workPointXState;
    *(s32*)(record + 0x38) = workPointYState;
    *(s32*)(record + 0x3C) = D_801469F4;
    *(u16*)(record + 0x2E) = patternGridData;
    originY = D_801F43BA;
    record[0x24] |= 0x88;
    previous = scratchpadWorkPointer;
    scratchpadWorkPointer = record;
    *(u16*)(record + 0x30) = originY;
    func_8014D290();
    stateClearWorkHead();
    scratchpadWorkPointer = previous;
    previous[9] = 2;
  }

  scratchpadWorkPointer[1] = scratchpadWorkPointer[1] + 1;
}
