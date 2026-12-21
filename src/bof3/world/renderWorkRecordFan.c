#include "bof3/bof3.h"
#include "gpu/prim.h"

void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* A projected screen pair of the shared 4-byte cells this overlay fills through
 * func_801AFF04. The original copies each pair as a 4-byte word block with
 * lwl/lwr and swl/swr, the form this compiler emits for a 4-byte aggregate of
 * alignment 1, so the pair stays a byte aggregate.
 */
typedef struct WorkScreenPair {
  u8 bytes[4];
} WorkScreenPair;

/* Work record of the six-record 0x1C-byte-stride table at 0x800E4800: five
 * pointers into the projected screen-pair cells, three colour bytes, four
 * bytes the printer and renderer do not read, and the ordering class at the
 * last byte. */
typedef struct WorkRecord {
  WorkScreenPair* p0;
  WorkScreenPair* p1;
  WorkScreenPair* p2;
  WorkScreenPair* p3;
  WorkScreenPair* p4;
  u8 r;
  u8 g;
  u8 b;
  u8 unk_17;
  u8 unk_18;
  u8 unk_19;
  u8 unk_1A;
  u8 order;
} WorkRecord;

/* Shared primitive seed helper that prepares the packet at g_PrimCursor. */
extern void seedTrianglePrimitive(void* primitive); /* @source 0x8017A97C */

/* @source 0x801F3124
 * @behavior Overlay triangle-fan drawer called by stepWorkRecordHandlers with
 *           one work record of the six-record 0x1C-byte-stride table at
 *           0x800E4800. It arms the draw mode for the texture page
 *           GetTPage(0, 1, 0x380, 0x100) on the primitive published at
 *           g_PrimCursor and appends the 0xC-byte draw-mode packet with the
 *           ordering class in the record's last byte, then emits four
 *           semi-transparent POLY_G3 packets at that same ordering class. Each
 *           packet takes the projected screen pair pointed at by record offset
 *           0x10 as vertex 0 and two of the other four pairs as vertices 1 and
 *           2 in the sequence (offset 0, offset 4), (offset 4, offset 0xC),
 *           (offset 0xC, offset 8) and (offset 8, offset 0). It seeds the
 *           primitive through seedTrianglePrimitive and SetSemiTrans, copies the three
 *           4-byte screen pairs with lwl/lwr and swl/swr word moves, writes the
 *           record colour triplet at offsets 0x14, 0x15 and 0x16 into vertex 0
 *           and its half values into both rim vertices, and appends each
 *           0x1C-byte packet through GpuAppendPrim. It takes the record pointer,
 *           returns nothing and reserves 0x28 bytes of frame with $ra at 0x20,
 *           $s1 at 0x1C and $s0 at 0x18.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkRecordFan(WorkRecord* record) {
  POLY_G3* prim;
  u8 half;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x380, 0x100), 0);
  GpuAppendPrim(record->order, 0xC);

  prim = (POLY_G3*)g_PrimCursor;
  seedTrianglePrimitive(prim);
  SetSemiTrans(prim, 1);
  *(WorkScreenPair*)((u8*)prim + 8) = *record->p4;
  *(WorkScreenPair*)((u8*)prim + 0x10) = *record->p0;
  *(WorkScreenPair*)((u8*)prim + 0x18) = *record->p1;
  prim->r0 = record->r;
  prim->g0 = record->g;
  prim->b0 = record->b;
  half = record->r >> 1;
  prim->r2 = half;
  prim->r1 = half;
  half = record->g >> 1;
  prim->g2 = half;
  prim->g1 = half;
  half = record->b >> 1;
  prim->b2 = half;
  prim->b1 = half;
  GpuAppendPrim(record->order, 0x1C);

  prim = (POLY_G3*)g_PrimCursor;
  seedTrianglePrimitive(prim);
  SetSemiTrans(prim, 1);
  *(WorkScreenPair*)((u8*)prim + 8) = *record->p4;
  *(WorkScreenPair*)((u8*)prim + 0x10) = *record->p1;
  *(WorkScreenPair*)((u8*)prim + 0x18) = *record->p3;
  prim->r0 = record->r;
  prim->g0 = record->g;
  prim->b0 = record->b;
  half = record->r >> 1;
  prim->r2 = half;
  prim->r1 = half;
  half = record->g >> 1;
  prim->g2 = half;
  prim->g1 = half;
  half = record->b >> 1;
  prim->b2 = half;
  prim->b1 = half;
  GpuAppendPrim(record->order, 0x1C);

  prim = (POLY_G3*)g_PrimCursor;
  seedTrianglePrimitive(prim);
  SetSemiTrans(prim, 1);
  *(WorkScreenPair*)((u8*)prim + 8) = *record->p4;
  *(WorkScreenPair*)((u8*)prim + 0x10) = *record->p3;
  *(WorkScreenPair*)((u8*)prim + 0x18) = *record->p2;
  prim->r0 = record->r;
  prim->g0 = record->g;
  prim->b0 = record->b;
  half = record->r >> 1;
  prim->r2 = half;
  prim->r1 = half;
  half = record->g >> 1;
  prim->g2 = half;
  prim->g1 = half;
  half = record->b >> 1;
  prim->b2 = half;
  prim->b1 = half;
  GpuAppendPrim(record->order, 0x1C);

  prim = (POLY_G3*)g_PrimCursor;
  seedTrianglePrimitive(prim);
  SetSemiTrans(prim, 1);
  *(WorkScreenPair*)((u8*)prim + 8) = *record->p4;
  *(WorkScreenPair*)((u8*)prim + 0x10) = *record->p2;
  *(WorkScreenPair*)((u8*)prim + 0x18) = *record->p0;
  prim->r0 = record->r;
  prim->g0 = record->g;
  prim->b0 = record->b;
  half = record->r >> 1;
  prim->r2 = half;
  prim->r1 = half;
  half = record->g >> 1;
  prim->g2 = half;
  prim->g1 = half;
  half = record->b >> 1;
  prim->b2 = half;
  prim->b1 = half;
  GpuAppendPrim(record->order, 0x1C);
}
