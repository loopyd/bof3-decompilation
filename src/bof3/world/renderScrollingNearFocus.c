#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

typedef struct Area03313PanelWork {
  u8 unk_00[2];
  u8 unk_02;
  u8 unk_03[8];
  u8 unk_0b;
  u8 unk_0c[0x28];
  s32 unk_34;
  s32 unk_38;
} Area03313PanelWork;

/* @source 0x1F800044 @kind data */
extern Area03313PanelWork* D_1F800044;
/* @source 0x1F800014 @kind data */
extern SVECTOR scratchpadVectors[];
/* @source 0x80143E6C @kind data */
extern s32 D_80143E6C;
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;
/* @source 0x80104001 @kind data */
extern u8 mapHeightState;
/* @source 0x8014930A @kind data */
extern s16 renderCellXState;
/* @source 0x8014930E @kind data */
extern s16 renderCellYState;
/* @source 0x801F503C @kind data */
extern u8 D_801F503C[];
/* @source 0x801F5040 @kind data */
extern u8 D_801F5040[];
/* @source 0x801F5044 @kind data */
extern u8 D_801F5044[];
/* @source 0x80155560 */
extern void func_80155560(u32 command, void* primitive, s32 mode);
/* @source 0x801559AC */
extern void* func_801559AC(s32 column, s32 row);
/* @source 0x80155A08 */
extern void linkGridPrimitive(s32 column, s32 row, s32 mode, s32 size);

/* @source 0x801F469C
 * @behavior Initializes work byte 2 and offsets halfword 0x3A by the frame
 * counter's low nibble. When shared byte 0x8014832E bit 4 is set, advances
 * word 0x38 by 0x800 plus (work byte 0x0B minus 2) shifted left ten and
 * wraps halfword 0x3A to -8 above the map height plus 8. Near the shared
 * focus halfwords, projects a pulsing textured quad at depth -0x300, then
 * draws a grid of semitransparent textured cells copied from shared lookup
 * results. Local tables 0x801F503C/5040/5044 supply texture origins and size;
 * the work halfword 0x38 scrolls the cell texture coordinates. No arguments
 * or return value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScrollingNearFocus(void) {
  volatile Area03313PanelWork* initialWork;
  Area03313PanelWork* scrollingWork;
  u32 primitive;
  SVECTOR* vertices;
  SVECTOR* corner;
  void* gridCell;
  s32 layer;
  s32 row;
  s32 column;
  s32 halfExtent;
  s32 x;
  s32 y;
  s32 tpage;
  long depth;
  long flag;

  initialWork = D_1F800044;
  if (initialWork->unk_02 == 0) {
    u8 initCount;
    u8 nextInitCount;

    initCount = initialWork->unk_02;
    nextInitCount = initCount + 1;
    FIELD_REF(u16, initialWork, 0x3au) += D_80143E6C & 0xf;
    initialWork->unk_02 = nextInitCount;
  }
  if ((D_8014832E & 4) == 0) {
    return;
  }

  scrollingWork = D_1F800044;
  layer = (s32)scrollingWork->unk_0b - 2;
  scrollingWork->unk_38 += 0x800;
  scrollingWork->unk_38 += layer << 10;
  if (mapHeightState + 8 < FIELD_REF(s16, scrollingWork, 0x3au)) {
    FIELD_REF(s16, scrollingWork, 0x3au) = -8;
  }

  scrollingWork = D_1F800044;
  if (abs(renderCellXState - FIELD_REF(s16, scrollingWork, 0x36u)) >= 0x1a &&
      abs(renderCellYState - FIELD_REF(s16, scrollingWork, 0x3au)) >= 0x1a) {
    return;
  }

  primitive = (u32)g_PrimCursor;
  row = 0;
  SetPolyFT4((POLY_FT4*)primitive);
  SetShadeTex((POLY_FT4*)primitive, 0);

  vertices = scratchpadVectors;
  x = (D_1F800044->unk_34 >> 9) - 0x3fc0;
  y = (D_1F800044->unk_38 >> 9) - 0x3fc0;

  SPAD_REF(SVECTOR, 0x14u).vz = -0x300;
  SPAD_REF(SVECTOR, 0x1cu).vz = -0x300;
  SPAD_REF(SVECTOR, 0x24u).vz = -0x300;
  SPAD_REF(SVECTOR, 0x2cu).vz = -0x300;

  halfExtent = ((2 - layer) * 256) + abs(0xf - (D_80143E6C & 0x1f));
  corner = vertices;
  corner->vx = x - halfExtent;
  SPAD_REF(SVECTOR, 0x14u).vy = y - halfExtent;
  (++corner)->vx = x + halfExtent;
  SPAD_REF(SVECTOR, 0x1cu).vy = y - halfExtent;
  (++corner)->vx = x - halfExtent;
  SPAD_REF(SVECTOR, 0x24u).vy = y + halfExtent;
  (++corner)->vx = x + halfExtent;
  SPAD_REF(SVECTOR, 0x2cu).vy = y + halfExtent;

  RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                (long*)(primitive + 8), (long*)(primitive + 0x10),
                (long*)(primitive + 0x18), (long*)(primitive + 0x20), &depth,
                &flag);

  func_80155560(layer | 0xbb509100u, (void*)primitive, 1);
  GpuAppendPrim(4, 0x28);

  for (row = 0; row < (2 - layer) * 4 + 1; row++) {
    for (column = 0; column < (2 - layer) * 4; column++) {
      gridCell = func_801559AC(
          FIELD_REF(s16, D_1F800044, 0x36u) - (2 - layer) + column,
          FIELD_REF(s16, D_1F800044, 0x3au) - (2 - layer) + row);
      if (gridCell == 0) {
        continue;
      }

      primitive = (u32)g_PrimCursor;
      SetPolyFT4((POLY_FT4*)primitive);
      SetShadeTex((POLY_FT4*)primitive, 0);
      SetSemiTrans((POLY_FT4*)primitive, 1);

      *(u32*)(primitive + 8) = *(u32*)((u8*)gridCell + 8);
      *(u32*)(primitive + 0x10) = *(u32*)((u8*)gridCell + 0x10);
      *(u32*)(primitive + 0x18) = *(u32*)((u8*)gridCell + 0x18);
      *(u32*)(primitive + 0x20) = *(u32*)((u8*)gridCell + 0x20);
      *(u16*)(primitive + 0x0e) = 0x78cb;

      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x12b;
      } else {
        tpage = 0x5b;
      }
      *(u16*)(primitive + 0x16) = tpage;

      *(u8*)(primitive + 4) = 0x28;
      *(u8*)(primitive + 5) = 0x28;
      *(u8*)(primitive + 6) = 0x28;

      *(u8*)(primitive + 0x0c) = D_801F503C[layer] + column * D_801F5044[layer];
      *(u8*)(primitive + 0x0d) = D_801F5040[layer] +
                                 row * D_801F5044[layer] -
                                 (D_801F5044[layer] *
                                  FIELD_REF(u16, D_1F800044, 0x38u)) /
                                     0x10000;
      *(u8*)(primitive + 0x14) =
          D_801F5044[layer] +
          (D_801F503C[layer] + column * D_801F5044[layer]);
      *(u8*)(primitive + 0x15) = D_801F5040[layer] +
                                 row * D_801F5044[layer] -
                                 (D_801F5044[layer] *
                                  FIELD_REF(u16, D_1F800044, 0x38u)) /
                                     0x10000;
      *(u8*)(primitive + 0x1c) = D_801F503C[layer] + column * D_801F5044[layer];
      *(u8*)(primitive + 0x1d) =
          D_801F5044[layer] +
          (D_801F5040[layer] + row * D_801F5044[layer] -
           (D_801F5044[layer] * FIELD_REF(u16, D_1F800044, 0x38u)) / 0x10000);
      *(u8*)(primitive + 0x24) =
          D_801F5044[layer] +
          (D_801F503C[layer] + column * D_801F5044[layer]);
      *(u8*)(primitive + 0x25) =
          D_801F5044[layer] +
          (D_801F5040[layer] + row * D_801F5044[layer] -
           (D_801F5044[layer] * FIELD_REF(u16, D_1F800044, 0x38u)) / 0x10000);

      linkGridPrimitive(
          (FIELD_REF(s16, D_1F800044, 0x36u) - (2 - layer) + column) << 16,
          (FIELD_REF(s16, D_1F800044, 0x3au) - (2 - layer) + row) << 16, 1, 0x28);
    }
  }
}
