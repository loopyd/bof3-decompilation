#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Shared projection helpers of the main executable, declared the way the
 * exact neighbours renderSemiTransparentQuad and projectSpriteEffect declare
 * them: func_801AFF04 projects the three-word point handed as arg0 into the
 * screen halfword pair at arg1, and func_801AFFD8 converts the size pair
 * handed at arg1 into the output entry at arg2. */
/* @source 0x801AFF04 */
extern void func_801AFF04(const void *arg0, void *arg1);
/* @source 0x801AFFD8 */
extern void func_801AFFD8(const void *arg0, void *arg1, void *arg2);

/* One 8-byte projected screen entry: func_801AFF04 writes the halfword pair
 * at +0x00/+0x02 and func_801AFFD8 writes the converted size pair at +0x00
 * of its output entry. */
typedef struct RenderWorkRecordQuadPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RenderWorkRecordQuadPoint;

/* Occupied record of the 0x10-entry, 0x18-byte-stride work table at
 * 0x800E4800 that the caller stateStepWorkRecords at 0x801F31C0 hands over.
 * Its leading four words are the vector this drawer projects, the word at
 * +0x10 is shifted right by six for the size halfword, and the ramp byte at
 * +0x14 feeds each of the three colour channels. The occupancy byte +0x15
 * and counter byte +0x16 are read by the caller, not here. */
typedef struct RenderWorkRecordQuadRecord {
  VECTOR position;
  u32 extent;
  u8 shade;
  u8 active;
  u8 counter;
  u8 pad_17;
} RenderWorkRecordQuadRecord;

/* @source 0x801F2EC8
 * @behavior Draws one translucent textured quad for an occupied record of the
 *           0x10-entry, 0x18-byte-stride work table at 0x800E4800, called by
 *           stateStepWorkRecords for each record whose occupancy byte 0x15 is
 *           nonzero. It requests texture page GetTPage(0, 1, 0x2C0, 0x100)
 *           for SetDrawMode on g_PrimCursor with both dither arguments zero,
 *           appends the 0xC-byte draw-mode packet through GpuAppendPrim at
 *           ordering-table slot 1, seeds g_PrimCursor as a POLY_FT4 with
 *           SetPolyFT4 and SetSemiTrans(prim, 1), copies the record leading
 *           four words into a local VECTOR and shifts its third word left by
 *           eight, and seeds the first screen entry x halfword with the
 *           record word +0x10 shifted right by six. It converts that size
 *           pair through func_801AFFD8 and projects the vector through
 *           func_801AFF04 into the same first screen entry, then writes the
 *           quad vertices from the projected pair and the one converted size
 *           halfword: x0 and x2 take screen x minus the size, x1 and x3 take
 *           screen x plus the size, y0 and y1 take screen y minus the size,
 *           and y2 and y3 take screen y plus the size. The texture cell is
 *           set by setUVWH to 0xE0/0x30 with size 0x1F, the CLUT comes from
 *           GetClut(0xA0, 0x1E3), the packet tpage is a fresh
 *           GetTPage(0, 1, 0x2C0, 0x100), the r0/g0/b0 bytes each reload the
 *           record ramp byte at +0x14, and the 0x28-byte packet is appended
 *           through GpuAppendPrim at slot 1. Takes the record pointer as its
 *           only argument, returns nothing, and keeps a 0x48-byte frame for
 *           $ra and $s0 through $s2 over the 0x20-byte screen and vector
 *           workspace. The span 0x801F2EC8-0x801F3083 is one complete function
 *           of 0x1BC bytes with its own prologue and one jr ra epilogue, so it
 *           is neither data nor a fragment; an exact scan of all 398 payloads
 *           under out/binaries found only its own bytes and a masked-jal scan
 *           found no relocation-different twin, so clone is ineligible. The
 *           exact neighbour lifts renderSemiTransparentQuad and
 *           projectSpriteEffect supplied the projection and quad spelling.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkRecordQuad(RenderWorkRecordQuadRecord *record) {
  RenderWorkRecordQuadPoint screen[2];
  VECTOR point;
  POLY_FT4 *prim;
  u16 edge_xm;
  u16 edge_xp;
  u16 edge_ym;
  u16 edge_yp;

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x2C0, 0x100), 0);
  GpuAppendPrim(1, 0xC);
  prim = (POLY_FT4 *)g_PrimCursor;
  SetPolyFT4(prim);
  SetSemiTrans(prim, 1);
  screen[0].x = (u16)(record->extent >> 6);
  point = record->position;
  point.vz <<= 8;
  func_801AFFD8(&point, &screen[0], &screen[1]);
  func_801AFF04(&point, &screen[0]);
  edge_xm = screen[0].x - screen[1].x;
  prim->x2 = edge_xm;
  prim->x0 = edge_xm;
  edge_xp = screen[0].x + screen[1].x;
  prim->x3 = edge_xp;
  prim->x1 = edge_xp;
  edge_ym = screen[0].y - screen[1].x;
  prim->y1 = edge_ym;
  prim->y0 = edge_ym;
  edge_yp = screen[0].y + screen[1].x;
  prim->y3 = edge_yp;
  prim->y2 = edge_yp;
  prim->clut = GetClut(0xA0, 0x1E3);
  prim->tpage = GetTPage(0, 1, 0x2C0, 0x100);
  setUVWH(prim, 0xE0, 0x30, 0x1F, 0x1F);
  prim->r0 = record->shade;
  prim->g0 = record->shade;
  prim->b0 = record->shade;
  GpuAppendPrim(1, 0x28);
}
