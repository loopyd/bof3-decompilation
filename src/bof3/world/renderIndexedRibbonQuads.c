#include "bof3/bof3.h"
#include "gpu/prim.h"

/* One of the nine 8-byte position records of this overlay's ribbon table:
 * unsigned halfword x, y and z followed by the leading colour and a padding
 * byte. */
typedef struct World03Area128RibbonPoint {
  u16 x;
  u16 y;
  u16 z;
  u8 color;
  u8 unk_07;
} World03Area128RibbonPoint;

/* One of the nine 4-byte edge records: signed rotation radius followed by the
 * unsigned trailing depth lane. */
typedef struct World03Area128RibbonEdge {
  s16 radius;
  u16 height;
} World03Area128RibbonEdge;

extern World03Area128RibbonPoint renderRibbonPointTable[]; /* @source 0x801F32E0 @kind table */
extern World03Area128RibbonEdge D_801F3328[]; /* @source 0x801F3328 @kind table */
extern u8 D_801F334C[]; /* @source 0x801F334C @kind table */
extern u8 D_801F3352[]; /* @source 0x801F3352 @kind data */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */
extern s16 D_801492DC; /* @source 0x801492DC @kind data */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* @source 0x8014E5A0 */
extern void appendRenderPrim(u32 ot_index, u32 primitive_size);
extern s32 GetGraphType(void);
/* @source 0x801782FC */
extern s32 mathSineFixed(s32 arg0);
/* @source 0x801783C8 */
extern s32 mathCosineFixed(s32 arg0);

/* @source 0x801F2C04
 * @behavior Arms the shared overlay state byte overlayDrawMode to 1, brackets the
 *           draw with two draw-mode packets chosen by double GetGraphType
 *           probes, and between them emits six semi-transparent Gouraud quads
 *           from the overlay's two ribbon tables. The opening mode is 0x2A5 for
 *           graph types 1 and 2 and 0xB5 otherwise, installed through
 *           SetDrawMode on g_PrimCursor with dfe 0, dtd 1 and a zero fifth
 *           argument, and its 0xC-byte packet is appended under ordering-table
 *           slot 4. The body then walks the six index entries at 0x801F334C up
 *           to 0x801F3352; each entry k pairs records k and k+1 of the 8-byte
 *           table at 0x801F32E0 with the 4-byte edge table at 0x801F3328.
 *           After SetPolyG4 and SetSemiTrans with 1, the two leading
 *           scratchpad vectors at 0x1F800014 take the record x, y and z lanes
 *           directly, while the two trailing vectors take record x and y plus
 *           the record signed radius rotated by the shared angle D_801492DC +
 *           0x200 through mathSineFixed for x and mathCosineFixed for y, divided
 *           by 4096, and take the edge record height for z. RotTransPers4
 *           projects the four vectors into the packet x0 to x3 slots, the
 *           leading colour triplet takes the first record colour, the second
 *           takes the next record colour, the two trailing colour triplets are
 *           zeroed, and the 0x24-byte packet is appended under slot 4. The
 *           closing mode is 0x225 for graph types 1 and 2 and 0x95 otherwise,
 *           installed with dtd 0 and appended under slot 4. Takes no arguments
 *           and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderIndexedRibbonQuads(void) {
  POLY_G4* prim;
  u8* p;
  s32 graph;
  s32 i;
  s16* angle;
  SVECTOR* v;
  long depth;
  long flag;

  overlayDrawMode = 1;
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x2A5;
  } else {
    graph = 0xB5;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(4, 0xC);
  angle = &D_801492DC;
  v = scratchpadVectors;
  p = D_801F334C;
  do {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    for (i = 0; i < 2; i++) {
      scratchpadVectors[i].vx = renderRibbonPointTable[*p + i].x;
      scratchpadVectors[i].vy = renderRibbonPointTable[*p + i].y;
      scratchpadVectors[i].vz = renderRibbonPointTable[*p + i].z;
    }
    for (i = 0; i < 2; i++) {
      scratchpadVectors[i + 2].vx =
          renderRibbonPointTable[*p + i].x +
          (D_801F3328[*p + i].radius *
               mathSineFixed(*angle + 0x200)) /
              4096;
      scratchpadVectors[i + 2].vy =
          renderRibbonPointTable[*p + i].y +
          (D_801F3328[*p + i].radius *
               mathCosineFixed(*angle + 0x200)) /
              4096;
      scratchpadVectors[i + 2].vz = D_801F3328[*p + i].height;
    }
    RotTransPers4(v, v + 1, v + 2, v + 3,
                  (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                  (long*)&prim->x3, &depth, &flag);
    prim->r0 = prim->g0 = prim->b0 = renderRibbonPointTable[*p].color;
    prim->r1 = prim->g1 = prim->b1 = renderRibbonPointTable[*p + 1].color;
    prim->b2 = prim->b3 = 0;
    prim->g2 = prim->g3 = 0;
    prim->r2 = prim->r3 = 0;
    GpuAppendPrim(4, 0x24);
    p++;
  } while ((s32)p < (s32)D_801F3352);
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x225;
  } else {
    graph = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, graph, 0);
  GpuAppendPrim(4, 0xC);
}
