#include "bof3/bof3.h"
#include "gpu/prim.h"

extern s32 D_80143E6C;

typedef struct RecordScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RecordScreenPoint;

void func_801AFF04(const void* arg0, void* arg1);
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F3A38
 * @behavior Overlay per-record wedge fan draw pass, called with one 0x18-byte
 *           work record from the table at 0x800E4800. It arms the draw mode for
 *           the texture page GetTPage(0, 1, 0x3C0, 0) on g_PrimCursor, queues
 *           the 0xC-byte draw-mode primitive at ordering-table index 1, converts
 *           the size pair whose first halfword is the record halfword 0x14
 *           through 0x801AFFD8 and projects the record position triple at +0x04
 *           through 0x801AFF04. It adds the low bit of D_80143E6C to the
 *           converted first halfword as the radius and emits 32
 *           semi-transparent POLY_G3 wedges around that projected centre, with
 *           the wedge angles advancing from 0 by 0x80 through the shared
 *           0x801783C8 and 0x801782FC samplers. The centre vertex takes the
 *           record byte 0x16 in all three channels and both arc vertices take
 *           record byte 0x17; each 0x1C-byte packet is queued at ordering-table
 *           index 1. Takes the record pointer and returns nothing; its
 *           0x48-byte frame holds three 8-byte screen entries and $s0-$s4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordWedgeFan(u8* record) {
  RecordScreenPoint screen[3];
  POLY_G3* prim;
  s16 radius;
  u16 phase;
  u8 centre;
  u8 rim;
  s32 turn;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  GpuAppendPrim(1u, 0x0cu);
  screen[0].x = FIELD_REF(u16, record, 0x14u);
  func_801AFFD8(record + 4, &screen[0], &screen[1]);
  func_801AFF04(record + 4, &screen[2]);
  radius = (s16)(screen[1].x + (D_80143E6C & 1));
  turn = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[2].x;
    prim->y0 = screen[2].y;
    phase = (u16)turn;
    prim->x1 = (u16)(screen[2].x +
                     ((radius * mathCosineFixed(phase)) >> 12));
    prim->y1 = (u16)(screen[2].y +
                     ((radius * mathSineFixed(phase)) >> 12));
    turn += 0x80;
    phase = (u16)turn;
    prim->x2 = (u16)(screen[2].x +
                     ((radius * mathCosineFixed(phase)) >> 12));
    prim->y2 = (u16)(screen[2].y +
                     ((radius * mathSineFixed(phase)) >> 12));
    centre = FIELD_REF(u8, record, 0x16u);
    prim->b0 = centre;
    prim->g0 = centre;
    prim->r0 = centre;
    rim = FIELD_REF(u8, record, 0x17u);
    prim->b2 = rim;
    prim->g2 = rim;
    prim->r2 = rim;
    prim->b1 = rim;
    prim->g1 = rim;
    prim->r1 = rim;
    GpuAppendPrim(1u, 0x1cu);
  } while (phase < 0x1000u);
}
