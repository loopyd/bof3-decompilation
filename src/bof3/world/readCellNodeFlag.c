#include "bof3/bof3.h"

extern u16 cellRefXState; /* @source 0x80149320 @kind data */
extern u16 cellRefYState; /* @source 0x80149322 @kind data */
extern s16 D_80149324; /* @source 0x80149324 @kind data */
extern s16 D_80149326; /* @source 0x80149326 @kind data */
extern u16 D_80141880[56][28]; /* @source 0x80141880 @kind table */
extern u16 D_80104024; /* @source 0x80104024 @kind data */

/* @source 0x801F30B8
 * @behavior Converts the signed cell coordinate pair through the resident
 *           view-origin halfwords 0x80149320 and 0x80149322 into a wrapped
 *           56-row by 28-column index, reads the resident cell-code table
 *           0x80141880, walks the 4-byte node chain selected by that code in
 *           the resident state block at 0x80104000 and returns the low bit of
 *           the first tagged node state word, or zero when no matching node
 *           exists. The row is (dx + dy + 1 + D_80149326) wrapped at 0x38, the
 *           column is ((dx - dy) / 2 + 1 + D_80149324) wrapped at 0x1C, the
 *           chain starts at stampRowStride + (code + D_80104024) * 4 and advances
 *           by the byte at node + 2 times four; only entries with high byte
 *           0x23, 0x24 or 0x25 are inspected, and a state word whose mask
 *           0xF000 equals 0x8000 returns its low bit.
 * @status partial
 * @match 98.06
 * @residual 101 of 103 instructions match; 412 bytes against 412 original.
 *           The first mismatch is the register that receives the column +1
 *           at +0x7C, and the state lookup adds the base to the first index
 *           term before scaling the second instead of after it.
 */
s32 readCellNodeFlag(s32 pos0, s32 pos1) {
  u16 originX;
  u16 originY;
  s16 dx;
  s16 dy;
  s32 row;
  s32 col;
  s32 rowAdd;
  u16 code;
  u32* node;
  u32* end;
  u8* stateAddr;
  u16 index;
  u32 entry;
  u32 state;

  originX = cellRefXState;
  originY = cellRefYState;
  dx = (s16)(pos0 - originX);
  dy = (s16)(pos1 - originY);
  row = dx + dy;
  if ((u32)row >= 0x38) {
    return 0;
  }
  rowAdd = row + 1;
  row = D_80149326 + rowAdd;
  row = (row < 0x38) ? row : row - 0x38;
  col = dx - dy;
  if ((u32)col >= 0x38) {
    return 0;
  }
  col = D_80149324 + (col / 2 + 1);
  col = (col < 0x1C) ? col : col - 0x1C;
  code = D_80141880[row][col];
  if (code == 0) {
    return 0;
  }
  node = PSX_PTR(u32, 0x80104000u) + D_80104024 + code;
  end = (u32*)((u8*)node + ((*(u16*)((u8*)node - 2) << 2) - 4));
  while (node != end) {
    entry = *node;
    if ((entry & 0xFF000000u) == 0x23000000u ||
        (entry & 0xFF000000u) == 0x24000000u ||
        (entry & 0xFF000000u) == 0x25000000u) {
      index = PSX_REF(u16, 0x80104028u);
      stateAddr = (u8*)PSX_PTR(u32, 0x80104000u) + (index << 2);
      state = *(u32*)(stateAddr + ((*(u16*)node) << 2));
      if ((state & 0xF000u) == 0x8000u) {
        return state & 1;
      }
    }
    node = (u32*)((u8*)node + (*(u8*)((u8*)node + 2) << 2));
  }
  return 0;
}
