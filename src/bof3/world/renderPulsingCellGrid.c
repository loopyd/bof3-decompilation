#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

/* Work record published at the shared scratchpad pointer cell 0x1F800044,
 * viewed at the offsets this drawer touches: the first-frame byte at 0x02, the
 * layer selector byte at 0x0B, the projected position words at 0x34 and 0x38.
 * The two screen halfwords at 0x36 and 0x3A are reached through FIELD_REF so no
 * struct field claims a role the bytes do not show. */
typedef struct World02Area08813PanelWork {
  u8 unk_00[2];
  u8 unk_02;
  u8 unk_03[8];
  u8 unk_0b;
  u8 unk_0c[0x28];
  s32 unk_34;
  s32 unk_38;
} World02Area08813PanelWork;

/* Work record of the current overlay step. */
/* @source 0x1F800044 @kind data */
extern World02Area08813PanelWork* scratchpadWorkRecord;

/* Scratchpad block at 0x1F800014 holding the four vertices of the projected
 * panel. */
/* @source 0x1F800014 @kind data */
extern SVECTOR scratchpadVectors[];

/* Shared frame counter: its low nibble advances the halfword at 0x3A and its
 * low five bits set the panel pulse. */
/* @source 0x80143E6C @kind data */
extern s32 D_80143E6C;

/* Shared gate byte whose bit 4 keeps the drawer active. */
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;

/* Shared map height byte the halfword at 0x3A wraps against. */
/* @source 0x80104001 @kind data */
extern u8 mapHeightState;

/* Shared focus halfwords the work halfwords at 0x36 and 0x3A are compared
 * with. */
/* @source 0x8014930A @kind data */
extern s16 renderCellXState;
/* @source 0x8014930E @kind data */
extern s16 renderCellYState;

/* Trailing byte tables of this payload, each indexed by work byte 0x0B minus
 * two: 0x801F6278 holds the cell's u origin, 0x801F627C its v origin and
 * 0x801F6280 the cell extent, which the two reachable layers read as 0x0A and
 * 0x0C. */
/* @source 0x801F6278 @kind data */
extern u8 D_801F6278[];
/* @source 0x801F627C @kind data */
extern u8 D_801F627C[];
/* @source 0x801F6280 @kind data */
extern u8 D_801F6280[];

/* Shared command helper that stamps the layer byte into the built packet. */
/* @source 0x80155560 */
extern void func_80155560(u32 command, void* primitive, s32 mode);
/* Shared cell lookup returning the projected record for a grid coordinate. */
/* @source 0x801559AC */
extern void* func_801559AC(s32 column, s32 row);
/* Shared cell queue taking both grid coordinates shifted left by sixteen. */
/* @source 0x80155A08 */
extern void linkGridPrimitive(s32 column, s32 row, s32 mode, s32 size);

/* Shared graphics-mode probe that selects the cell tpage value. */
/* @source 0x8017B2B4 */
extern s32 GetGraphType(void);

/* @source 0x801F52C8
 * @behavior Initializes work byte 0x02 and adds the low nibble of the shared
 *           frame counter 0x80143E6C to work halfword 0x3A. Returns while bit 4
 *           of the shared byte 0x8014832E is clear, then advances work word
 *           0x38 by 0x800 plus the layer value shifted left ten, where the
 *           layer is work byte 0x0B minus two, and wraps work halfword 0x3A to
 *           -8 once it exceeds the map height byte 0x80104001 plus eight.
 *           Returns again unless either shared focus halfword 0x8014930A or
 *           0x8014930E lies within 0x1A of work halfword 0x36 or 0x3A. It then
 *           projects one textured quad at depth -0x300 whose half extent is the
 *           layer-derived width plus the shared counter low five bits mirrored
 *           around 0xF, builds it through SetPolyFT4 and SetShadeTex, hands it
 *           to 0x80155560 with the layer byte out of 0xBB509100 and reserves it
 *           through GpuAppendPrim(4, 0x28). It then walks a (2 - layer) * 4 + 1
 *           by (2 - layer) * 4 grid: for each cell it looks the two work
 *           halfwords at 0x36 and 0x3A biased by -2 + layer plus the cell column
 *           and row up in the shared 0x801559AC lookup, and, when that returns a
 *           record, re-seeds the current primitive from g_PrimCursor, copies the
 *           four projected position words at offsets 0x08/0x10/0x18/0x20 of the
 *           record into it, stamps clut 0x78CB at 0x0E and the colour byte 0x28
 *           at 0x04 through 0x06, takes tpage 0x12B for graphics types 1 and 2
 *           and 0x5B otherwise at 0x16, fills the texture window from this
 *           payload's trailing byte tables 0x801F6278 (u origin), 0x801F627C
 *           (v origin) and 0x801F6280 (cell extent) at index layer, scrolling v
 *           by (extent * (work u16 at 0x38)) / 0x10000, and queues the cell
 *           through 0x80155A08 with both coordinates shifted left by 16. Takes
 *           no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPulsingCellGrid(
    void) {
  volatile World02Area08813PanelWork* first_frame;
  World02Area08813PanelWork* scratch;
  u32 primitive;
  SVECTOR* vertices;
  SVECTOR* right;
  SVECTOR* lower;
  SVECTOR* last;
  void* record;
  s32 layer;
  s32 scroll;
  s32 row;
  s32 column;
  s32 half;
  s32 x;
  s32 y;
  s32 cellX;
  s32 cellY;
  s32 linkX;
  s32 linkY;
  s32 tpage;
  long depth;
  long flag;

  first_frame = scratchpadWorkRecord;
  if (first_frame->unk_02 == 0) {
    u8 count;
    u8 next;

    count = first_frame->unk_02;
    next = count + 1;
    FIELD_REF(u16, first_frame, 0x3au) += D_80143E6C & 0xf;
    first_frame->unk_02 = next;
  }
  if ((D_8014832E & 4) == 0) {
    return;
  }

  scratch = scratchpadWorkRecord;
  layer = (s32)scratch->unk_0b - 2;
  scroll = scratch->unk_38 + 0x800;
  scratch->unk_38 = scroll + (layer << 10);
  if (mapHeightState + 8 < FIELD_REF(s16, scratch, 0x3au)) {
    FIELD_REF(s16, scratch, 0x3au) = -8;
  }

  scratch = scratchpadWorkRecord;
  if (abs(renderCellXState - FIELD_REF(s16, scratch, 0x36u)) >= 0x1a &&
      abs(renderCellYState - FIELD_REF(s16, scratch, 0x3au)) >= 0x1a) {
    return;
  }

  primitive = (u32)g_PrimCursor;
  row = 0;
  SetPolyFT4((POLY_FT4*)primitive);
  SetShadeTex((POLY_FT4*)primitive, 0);

  half = ((2 - layer) * 256) + abs(0xf - (D_80143E6C & 0x1f));
  x = (scratchpadWorkRecord->unk_34 >> 9) - 0x3fc0;
  y = (scratchpadWorkRecord->unk_38 >> 9) - 0x3fc0;
  vertices = scratchpadVectors;
  right = vertices + 1;
  lower = vertices + 2;
  last = vertices + 3;
  vertices->vz = -0x300;
  right->vz = -0x300;
  lower->vz = -0x300;
  last->vz = -0x300;

  vertices->vx = x - half;
  SPAD_REF(s16, 0x16u) = y - half;
  right->vx = x + half;
  SPAD_REF(s16, 0x1eu) = y - half;
  lower->vx = x - half;
  SPAD_REF(s16, 0x26u) = y + half;
  last->vx = x + half;
  SPAD_REF(s16, 0x2eu) = y + half;

  RotTransPers4(vertices, right, lower, last,
                (long*)(primitive + 8), (long*)(primitive + 0x10),
                (long*)(primitive + 0x18), (long*)(primitive + 0x20), &depth,
                &flag);

  func_80155560(layer | 0xbb509100u, (void*)primitive, 1);
  GpuAppendPrim(4, 0x28);

  for (row = 0; row < (2 - layer) * 4 + 1; row++) {
    for (column = 0; column < (2 - layer) * 4; column++) {
      cellX = FIELD_REF(s16, scratchpadWorkRecord, 0x36u) - 2;
      cellY = FIELD_REF(s16, scratchpadWorkRecord, 0x3au) - 2;
      record = func_801559AC(cellX + layer + column, cellY + layer + row);
      if (record == 0) {
        continue;
      }

      primitive = (u32)g_PrimCursor;
      SetPolyFT4((POLY_FT4*)primitive);
      SetShadeTex((POLY_FT4*)primitive, 0);
      SetSemiTrans((POLY_FT4*)primitive, 1);

      *(u32*)(primitive + 8) = *(u32*)((u8*)record + 8);
      *(u32*)(primitive + 0x10) = *(u32*)((u8*)record + 0x10);
      *(u32*)(primitive + 0x18) = *(u32*)((u8*)record + 0x18);
      *(u32*)(primitive + 0x20) = *(u32*)((u8*)record + 0x20);
      *(u16*)(primitive + 0x0e) = 0x78cb;

      tpage = GetGraphType() == 1 || GetGraphType() == 2 ? 0x12b : 0x5b;
      *(u16*)(primitive + 0x16) = tpage;

      *(u8*)(primitive + 4) = 0x28;
      *(u8*)(primitive + 5) = 0x28;
      *(u8*)(primitive + 6) = 0x28;

      *(u8*)(primitive + 0x0c) = D_801F6278[layer] + column * D_801F6280[layer];
      *(u8*)(primitive + 0x0d) =
          D_801F627C[layer] + row * D_801F6280[layer] -
          (D_801F6280[layer] * FIELD_REF(u16, scratchpadWorkRecord, 0x38u)) / 0x10000;
      *(u8*)(primitive + 0x14) =
          D_801F6280[layer] +
          (D_801F6278[layer] + column * D_801F6280[layer]);
      *(u8*)(primitive + 0x15) =
          D_801F627C[layer] + row * D_801F6280[layer] -
          (D_801F6280[layer] * FIELD_REF(u16, scratchpadWorkRecord, 0x38u)) / 0x10000;
      *(u8*)(primitive + 0x1c) = D_801F6278[layer] + column * D_801F6280[layer];
      *(u8*)(primitive + 0x1d) =
          D_801F6280[layer] +
          (D_801F627C[layer] + row * D_801F6280[layer] -
           (D_801F6280[layer] * FIELD_REF(u16, scratchpadWorkRecord, 0x38u)) / 0x10000);
      *(u8*)(primitive + 0x24) =
          D_801F6280[layer] +
          (D_801F6278[layer] + column * D_801F6280[layer]);
      *(u8*)(primitive + 0x25) =
          D_801F6280[layer] +
          (D_801F627C[layer] + row * D_801F6280[layer] -
           (D_801F6280[layer] * FIELD_REF(u16, scratchpadWorkRecord, 0x38u)) / 0x10000);

      linkX = FIELD_REF(s16, scratchpadWorkRecord, 0x36u) - 2;
      linkY = FIELD_REF(s16, scratchpadWorkRecord, 0x3au) - 2;
      linkGridPrimitive((linkX + layer + column) << 16,
                        (linkY + layer + row) << 16, 1, 0x28);
    }
  }
}
