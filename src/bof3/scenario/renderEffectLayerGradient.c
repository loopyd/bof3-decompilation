#include "bof3/bof3.h"
#include "gpu/prim.h"

typedef struct ScenarioScena0700ScreenWord {
  u16 x;
  u16 y;
} ScenarioScena0700ScreenWord;

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 func_801786E8(s32 value);

/* @source 0x801F9330
 * @behavior Effect-table pass for the block handed in $a0. It first shifts the
 * screen pairs of rows 6 down to 0 at offset 0x10 + row * 0x80 into the next
 * row's slot at offset 0x90 + row * 0x80 (32 four-byte pairs per row). It fills
 * 0x20-byte projection scratch through func_801AFE18, then projects 32 points
 * into the first row. Each point uses the halfword at 0x510 and an angle that
 * advances by 0x80. The dot product with the triple at 0x514 through 0x51C
 * determines its shade at 0x410 + index: 7 for a nonpositive product, otherwise
 * 7 plus the high nibble of the 12-bit result of func_801786E8(product),
 * scaled by 8 after clamping the result to 0xFFF. The frame offsets are added
 * to block words 0, 4 and 8 before projection. Finally it arms the quad mode with GetTPage
 * and SetDrawMode, then emits seven rows of 32 semi-transparent POLY_G4 quads
 * between consecutive rows: vertex 0 and 1 come from the current row's column
 * and next column, vertex 2 and 3 from the next row's same columns, colors 0
 * and 1 are the current row shade bytes at the column and next column scaled by
 * (7 - row) / 7, and colors 2 and 3 are the next row's shade byte at the column
 * scaled by (6 - row) / 7; every quad is appended with class 1 and size 0x24.
 * It takes the block pointer in $a0, returns nothing, and its 0x90-byte frame
 * keeps $ra and $s0-$s7 plus $fp, the point and product triples, the projection
 * scratch, a row offset and a shade pointer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderEffectLayerGradient(u8* block) {
  s32 prod[3];
  s32 point[3];
  u8 scratch[0x20];
  POLY_G4* prim;
  s8 row;
  s8 col;
  s8 next;
  u16 angle;
  s32 rowShade;
  s32 rowOffset;
  s32 color;
  s32 screenOffset;
  u8* shade;
  u8* nextShade;
  u16 tpage;

  for (row = 6; row >= 0; row--) {
    u8* dstRow;
    u8* srcRow;
    col = 0;
    dstRow = block + (row << 7) + 0x90;
    srcRow = block + (row << 7) + 0x10;
    do {
      *(ScenarioScena0700ScreenWord*)(dstRow + col * 4) =
          *(ScenarioScena0700ScreenWord*)(srcRow + col * 4);
      col++;
    } while (col < 0x20);
  }
  func_801AFE18(scratch);
  angle = 0;
  row = 0;
  do {
    prod[0] =
        (mathSineFixed(*(u16*)(block + 0x510)) * mathCosineFixed(angle)) >> 12;
    prod[1] =
        (mathSineFixed(*(u16*)(block + 0x510)) * mathSineFixed(angle)) >> 12;
    prod[2] = mathCosineFixed(*(u16*)(block + 0x510));
    rowOffset = *(s32*)(block + 0x514) * prod[0] +
                *(s32*)(block + 0x518) * prod[1] +
                *(s32*)(block + 0x51C) * prod[2];
    if (rowOffset <= 0) {
      (block + row)[0x410] = 7;
    } else {
      rowShade = func_801786E8(rowOffset);
      if (rowShade >= 0x1000) {
        rowShade = 0xFFF;
      }
      (block + row)[0x410] = (u8)(((rowShade & 0xF00) >> 5) + 7);
    }
    point[0] = *(s32*)(block + 0) + (prod[0] << 5);
    point[1] = *(s32*)(block + 4) + (prod[1] << 5);
    point[2] = *(s32*)(block + 8) + (prod[2] << 13);
    func_801AFF04(point, block + 0x10 + row * 4);
    angle += 0x80;
    row++;
  } while (row < 0x20);

  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(1, 0xC);
  row = 0;
  do {
    col = 0;
    do {
      next = (col + 1) & 0x1F;
      prim = (POLY_G4*)g_PrimCursor;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      screenOffset = row << 7;
      prim->x0 = *(u16*)(block + (col * 4 + screenOffset) + 0x10);
      prim->y0 = *(u16*)(block + (col * 4 + screenOffset) + 0x12);
      prim->x1 = *(u16*)(block + (next * 4 + screenOffset) + 0x10);
      prim->y1 = *(u16*)(block + (next * 4 + screenOffset) + 0x12);
      shade = (u8*)((row << 5) + (u32)block) + 0x410;
      color = (s32)((s32)shade[col] * (7 - row)) / 7;
      prim->r0 = color;
      prim->g0 = color;
      prim->b0 = color;
      color = (s32)((s32)shade[next] * (7 - row)) / 7;
      prim->r1 = color;
      prim->g1 = color;
      prim->b1 = color;
      prim->x2 = *(u16*)(block + (col * 4 + ((row + 1) << 7)) + 0x10);
      prim->y2 = *(u16*)(block + (col * 4 + ((row + 1) << 7)) + 0x12);
      prim->x3 = *(u16*)(block + (next * 4 + ((row + 1) << 7)) + 0x10);
      prim->y3 = *(u16*)(block + (next * 4 + ((row + 1) << 7)) + 0x12);
      nextShade = (u8*)((row << 5) + (u32)block) + 0x430;
      color = (s32)((s32)nextShade[col] * (6 - row)) / 7;
      prim->r2 = color;
      prim->g2 = color;
      prim->b2 = color;
      color = (s32)((s32)nextShade[col] * (6 - row)) / 7;
      prim->r3 = color;
      prim->g3 = color;
      prim->b3 = color;
      GpuAppendPrim(1, 0x24);
      col++;
    } while (col < 0x20);
    row++;
  } while (row < 7);
}
