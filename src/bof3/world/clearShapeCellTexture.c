#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell of the overlay run. Spelled as the named
 * fixed address rather than through the constant-address accessor, because the
 * original re-emits `lui $vN,0x1F80` plus the folded `lw $vN,68($vN)` at each
 * record read, including the loop tests. The `D_<ADDRESS>` spelling binds with
 * no map row.
 * @source 0x1F800044 @kind unknown
 */
extern u8* D_1F800044;

/* Shape-rectangle table of this overlay: five records of four bytes each, and
 * the payload handler table at 0x801F47E8 begins where the fifth record ends.
 * The work record signed halfword at +0x36 selects the record, scaled by four,
 * and record byte 0 is the first column, byte 1 the first row, byte 2 the last
 * column and byte 3 the last row. The body materialises each column with its
 * own `lui` of that address, so the four columns stay separate bindings
 * instead of one wider record view.
 * @source 0x801F47D4 @kind table
 */
extern u8 stateShapeRectTable[];
/* @source 0x801F47D5 @kind table */
extern u8 D_801F47D5[];
/* @source 0x801F47D6 @kind table */
extern u8 D_801F47D6[];
/* @source 0x801F47D7 @kind table */
extern u8 D_801F47D7[];

/* Resident map block of the main executable. The body materialises the block
 * base once as a pointer and then reads the row stride from the block base
 * itself and the two header cells below at their fixed addresses: `lbu` of the
 * byte at 0x80104001 and `lhu` of the halfword at 0x80104002.
 * @source 0x80104001 @kind data
 */
extern u8 mapHeightState;
/* @source 0x80104002 @kind data */
extern u16 D_80104002;

/* Shared texture-record table of the main executable whose 0x50-byte record
 * entries the `record` answer of func_801558F0 indexes. This body adds no
 * 0x80143D44 * 0x28 cursor bias, unlike the neighbouring state-2 handler at
 * 0x801F2FE4, so the table base is the whole attachment base here.
 * @source 0x8012D880 @kind table
 */
extern u8 D_8012D880[];

/* Shared cell-record resolver and texture attacher of the main executable, both
 * outside this payload, so this target's generated undefined_funcs_auto.txt
 * binds their addresses and no map row is owed. */
s32 func_801558F0(s32 x, s32 y);
void func_80155560(u32 command, void* state, s32 mode);

/* @source 0x801F2D2C
 * @behavior Handler index 0 of the work-record state-byte-2 dispatch run of
 *           this overlay: the payload handler table at 0x801F47E8 holds this
 *           address at word 0, so the body has no `jal` caller. It stores zero
 *           into byte +9 of the work record published through the scratchpad
 *           pointer cell 0x1F800044 and then walks the shape table at
 *           0x801F47D4 with the stride-four index of the record signed halfword
 *           at +0x36. A shape record is a map rectangle, so the outer loop
 *           covers its rows and the inner loop its columns. The body
 *           materialises the resident map block at 0x80104000 once as a
 *           pointer before the row loop and reads, for each cell, the row
 *           stride byte at that block base, the byte at 0x80104001 and the
 *           halfword at 0x80104002. It takes the halfword grid entry at the
 *           block base plus 0x80104002 * 4 plus row * stride * 2 plus column *
 *           2 and addresses the cell command word at the block base plus
 *           ((stride * 0x80104001 + 1) >> 1) * 4 plus 0x80104002 * 4 plus four
 *           times that grid entry. It keeps every bit of that command word
 *           except bits 19 to 23, which it clears to zero, and then resolves
 *           the cell record with 0x801558F0; when that answer is nonzero it
 *           hands the command word and the record 0x50-byte entry of
 *           0x8012D880 to the texture helper 0x80155560 with mode 2. Both loop
 *           tests re-read the scratchpad pointer cell and the record halfword,
 *           because a store through the loaded cell pointer may alias the cell.
 *           After the walk the body increments the record dispatch byte at +2
 *           through the cell pointer the last loop test left loaded, which
 *           hands the record to handler index 1 of the same state-byte-2 run.
 *           Takes no arguments and returns nothing; its 0x28-byte frame keeps
 *           ra and the four saved registers, and the first record-pointer load
 *           precedes the frame creation.
 *
 * Shape evidence: the statement order, operand forms, loop shape, local
 *   declarations and cell-reload style come from the exact lift at 0x801F2FE4
 *   (stampShapeCellTexture), the state-2 handler of the same run, whose body
 *   differs by the clamped byte +9 step count it stores into bits 19 to 23,
 *   by the 0x80143D44 * 0x28 cursor bias of its texture base, by its texture
 *   mode 1 and by its closing work-area reset instead of this body dispatch
 *   byte increment. One payload scan over out/binaries found these 488 bytes at
 *   offset 0x12C in this payload alone, so no byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearShapeCellTexture(
    void) {
  u8* mapWork;
  u8* work;
  u32 areaBase;
  u32 biasBase;
  u32 cellOffset;
  u32* entry;
  s32 record;
  s32 col;
  s32 row;
  s32 shapeOffset;

  D_1F800044[9] = 0;

  work = D_1F800044;
  shapeOffset = FIELD_REF(s16, work, 0x36) * 4;
  for (row = D_801F47D5[shapeOffset]; row <= D_801F47D7[shapeOffset]; row++) {
    mapWork = PSX_PTR(u8, 0x80104000);
    shapeOffset = FIELD_REF(s16, work, 0x36) * 4;
    for (col = stateShapeRectTable[shapeOffset]; col <= D_801F47D6[shapeOffset]; col++) {
      areaBase = ((mapWork[0] * mapHeightState + 1) >> 1) * 4 + (u32)mapWork;
      biasBase = D_80104002 * 4;
      cellOffset = col * 2 + (biasBase + row * mapWork[0] * 2);
      biasBase += areaBase;
      entry = (u32*)(biasBase + PSX_REF(u16, cellOffset + (u32)mapWork) * 4);
      *entry = *entry & 0xFF07FFFF;
      record = func_801558F0(col, row);
      if (record != 0) {
        u8* textureBase;
        record *= 0x50;
        textureBase = D_8012D880;
        func_80155560(*entry, PSX_PTR(u8, record + (u32)textureBase), 2);
      }
      shapeOffset = FIELD_REF(s16, D_1F800044, 0x36) * 4;
    }
    work = D_1F800044;
    shapeOffset = FIELD_REF(s16, work, 0x36) * 4;
  }

  work[2]++;
}
