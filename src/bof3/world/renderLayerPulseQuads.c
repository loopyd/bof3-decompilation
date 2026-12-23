#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

/* Scratchpad work record pointer cell shared by all overlays; the reviewed
 * target map does not bind this word, so it stays address-anchored. Each block
 * that crosses a call re-reads the cell, as the original's own load count
 * shows. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* Scratchpad vector deck at 0x1F800014 that RotTransPers4 projects; the first
 * vector's y and z lanes are reached through the vector symbol, while its x
 * lane and every other lane are addressed through the saved vector base. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind unknown */

/* Shared effect bank byte whose bit 0x04 gates the whole drawing pass. */
extern u8 D_8014832E; /* @source 0x8014832E @kind data */

/* Shared frame counter: its low five bits set the pulse half extent. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Trailing byte table of this payload, two bytes per row (the bytes at
 * 0x801F4AC4 and 0x801F4AC5); the work record halfword +0x34 zero test selects
 * row 0 or row 1. */
extern u8 D_801F4AC4[][2]; /* @source 0x801F4AC4 @kind data */

/* Shared primitive texture-state filler of the main executable. */
extern void func_80155560(u32 command, void* primitive, s32 mode); /* @source 0x80155560 */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F39BC
 * @behavior Draws three layered textured quads from the work record published
 *           at the scratchpad pointer cell 0x1F800044. While work byte +0x02 is
 *           zero it seeds the record: work word +0x10 takes the layer index
 *           (work byte +0x0B minus 0x4B) scaled by 0x600 plus (rand() & 0xFF)
 *           + 0xC00; work halfwords +0x2E and +0x30 take the two bytes of row
 *           0 or row 1 of the payload table D_801F4AC4 (bytes at 0x801F4AC4
 *           and 0x801F4AC5), selected by the zero test of the record halfword
 *           +0x34; work halfword +0x3A gains rand() & 7 and work byte +0x02
 *           advances by one. It returns unless bit 0x04 of the shared effect
 *           bank byte D_8014832E is set. It then adds work word +0x10 to work
 *           word +0x38 and wraps work halfword +0x3A to the value of work
 *           halfword +0x2E once the signed halfword +0x30 is less than the
 *           signed halfword +0x3A. The three quads step right by 0xA00 and
 *           down by 0x180 from a base of (work[0x34] >> 9) - 0x4EC0 in x and
 *           (work[0x38] >> 9) - 0x3FC0 in y, with half extent ((2 - layer) <<
 *           8) + abs(0xF - (frame counter D_80143E6C & 0x1F)) and depth 0xB00.
 *           Draw mode is armed on g_PrimCursor through SetDrawMode with the
 *           texture page chosen by GetGraphType (0x225 for types 1 and 2, 0x95
 *           otherwise) and a 0xC-byte packet appended through GpuAppendPrim
 *           with slot 6; each quad is stamped through SetPolyFT4 and
 *           SetShadeTex, projected by RotTransPers4 into the primitive vertex
 *           slots, given its texture state by func_80155560 with the layer
 *           index ORed into 0xBB509100, and appended as 0x28 bytes under slot
 *           6. Takes no arguments and returns nothing; the 0x70-byte frame
 *           keeps $ra, $fp and $s0-$s7 across the calls and the two projection
 *           results at +0x28/+0x2C.
 * @status partial
 * @match 99.50
 * @residual Live comparison: 200/201 instructions, 804 bytes against the
 * 804-byte original. The single differing instruction is the pre-loop
 * constant load li s7,2816: the original places it at +0x1C4 after the
 * vertices address setup lui s1/addiu s1, while the current build places it
 * at +0x1BC before that pair. The loop, every store order, every register and
 * the other 200 instructions match.
 */
void renderLayerPulseQuads(
    void) {
  POLY_FT4* prim;
  SVECTOR* vertices;
  s32 tpage;
  s32 half;
  s32 x;
  s32 y;
  s32 layer;
  s32 i;
  s32 z;
  long depth;
  long flag;

  {
    u8* work;

    work = D_1F800044;
    layer = (s32)work[0x0B] - 0x4B;
    if (work[0x02] == 0) {
      s32 r;
      u8 c;
      u8* w1;
      u8* w2;

      r = (rand() & 0xFF) + 0xC00;
      w1 = D_1F800044;
      FIELD_REF(s32, w1, 0x10) = layer * 0x600 + r;
      FIELD_REF(u16, w1, 0x2E) =
          D_801F4AC4[FIELD_REF(u16, w1, 0x34) == 0][0];
      FIELD_REF(u16, w1, 0x30) =
          D_801F4AC4[FIELD_REF(u16, w1, 0x34) == 0][1];
      r = rand();
      w2 = D_1F800044;
      c = w2[0x02] + 1;
      FIELD_REF(u16, w2, 0x3A) = FIELD_REF(u16, w2, 0x3A) + (r & 7);
      w2[0x02] = c;
    }
  }
  if ((D_8014832E & 4) == 0) {
    return;
  }

  {
    u8* w3;

    w3 = D_1F800044;
    FIELD_REF(s32, w3, 0x38) =
        FIELD_REF(s32, w3, 0x38) + FIELD_REF(s32, w3, 0x10);
    if (FIELD_REF(s16, w3, 0x3A) > FIELD_REF(s16, w3, 0x30)) {
      FIELD_REF(u16, w3, 0x3A) = FIELD_REF(u16, w3, 0x2E);
    }
  }
  {
    u8* w4;

    w4 = D_1F800044;
    x = ((s32)FIELD_REF(u32, w4, 0x34) >> 9) - 0x4EC0;
    y = ((s32)FIELD_REF(u32, w4, 0x38) >> 9) - 0x3FC0;
  }
  half = ((2 - layer) << 8) + abs(0xF - (D_80143E6C & 0x1F));

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(6, 0xC);

  i = 0;
  vertices = scratchpadVectors;
  z = 0xB00;
  for (; i < 3; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    vertices[0].vx = x - half + i * 0xA00;
    scratchpadVectors[0].vy = y - half + i * 0x180;
    scratchpadVectors[0].vz = z;
    vertices[1].vx = x + half + i * 0xA00;
    vertices[1].vy = y - half + i * 0x180;
    vertices[1].vz = z;
    vertices[2].vx = x - half + i * 0xA00;
    vertices[2].vy = y + half + i * 0x180;
    vertices[3].vy = y + half + i * 0x180;
    vertices[2].vz = z;
    vertices[3].vx = x + half + i * 0xA00;
    vertices[3].vz = z;
    RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                  (long*)((u8*)prim + 8), (long*)((u8*)prim + 0x10),
                  (long*)((u8*)prim + 0x18), (long*)((u8*)prim + 0x20), &depth,
                  &flag);
    func_80155560(layer | 0xBB509100u, (void*)prim, 1);
    GpuAppendPrim(6, 0x28);
  }
}
