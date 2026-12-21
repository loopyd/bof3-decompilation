#include "bof3/bof3.h"
#include "gpu/prim.h"

void func_801AFF04(const void* arg0, void* arg1);
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F9BDC
 * @behavior Emits the sixteen-triangle semi-transparent fan of one effect
 * record. It first projects the record's position pair at offsets 4 and 8 with
 * the shared distance at 0x8015477C shifted left 16 as depth through
 * func_801AFF04 into a local screen pair, then adds (mathCosineFixed(0) << 2) and
 * (mathSineFixed(0) << 2) to that pair and projects again into a second pair.
 * Each of sixteen iterations re-reads g_PrimCursor, stamps the primitive through
 * seedTrianglePrimitive, marks it semi-transparent, writes the first projected pair as
 * vertex 0 and the second as vertex 1, advances the running phase by 0x100, then
 * projects the record position offset by the phase samples scaled left by two
 * with the shared distance as depth as vertex 2. The first colour triplet is
 * 0x40 grey and the other two are black, and the packet is appended through
 * GpuAppendPrim with class 1 and the 0x1C-byte POLY_G3 size. Takes the record
 * pointer in $a0, returns nothing, and its 0x50-byte frame keeps $ra and
 * $s0-$s5 plus the local point and screen pairs.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderEffectEntryFan(u8* record) {
  POLY_G3* prim;
  u16 screenA[4];
  u16 screenB[4];
  s32 point[3];
  u16 phase;
  s32 step;
  u8 i;

  point[0] = *(s32*)(record + 4);
  point[1] = *(s32*)(record + 8);
  point[2] = sampleMapHeight(*(s32*)(record + 4), *(s32*)(record + 8)) << 16;
  func_801AFF04(point, screenA);
  point[0] = *(s32*)(record + 4) + (mathCosineFixed(0) << 2);
  point[1] = *(s32*)(record + 8) + (mathSineFixed(0) << 2);
  point[2] = sampleMapHeight(*(s32*)(record + 4), *(s32*)(record + 8)) << 16;
  func_801AFF04(point, screenB);
  step = 0;
  i = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screenA[0];
    prim->y0 = screenA[1];
    step += 0x100;
    phase = (u16)step;
    prim->x1 = screenB[0];
    prim->y1 = screenB[1];
    point[0] = *(s32*)(record + 4) + (mathCosineFixed(phase) << 2);
    point[1] = *(s32*)(record + 8) + (mathSineFixed(phase) << 2);
    point[2] = sampleMapHeight(*(s32*)(record + 4), *(s32*)(record + 8)) << 16;
    func_801AFF04(point, screenB);
    prim->x2 = screenB[0];
    prim->y2 = screenB[1];
    prim->r0 = 0x40;
    prim->g0 = 0x40;
    prim->b0 = 0x40;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = 0;
    prim->g2 = 0;
    prim->b2 = 0;
    GpuAppendPrim(1, 0x1C);
    i++;
  } while (i < 0x10);
}
