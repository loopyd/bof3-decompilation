#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
extern s16 D_800E595C[];
extern s16 D_800E5960[];
extern u16 D_800E686C[];
extern u16 D_800E6FF4[];
extern u8 D_800E7FF4[];

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);

/* @source 0x801FA38C
 * @behavior Per-frame effect draw pass. It fills the 0x20-byte projection
 * scratch through func_801AFE18 and projects the 0x1E2 records of the
 * 0x800E595C table: for each record it adds the scratchpad work object's
 * position words at 0x34, 0x38 and 0x3C to the record's signed halfwords at
 * offsets 0, 2 and 4 scaled left by 5, 5 and 13 (plus 0x2000000 in z) and hands
 * the point to func_801AFF04 with the record's screen pair at 0x800E686C. It
 * arms the quad draw mode with GetTPage(0, 1, 0x3C0, 0), SetDrawMode at
 * g_PrimCursor and the 0x0C-byte mode packet, then emits 0x200 semi-transparent
 * POLY_G4 quads: each takes its four vertex indices from the 0x800E6FF4 table,
 * looks their screen pairs up in 0x800E686C and their grey byte in 0x800E7FF4,
 * and appends the 0x24-byte packet with allocation class 1. It takes no
 * arguments, returns nothing, and its 0x68-byte frame keeps $ra, $s0-$s5, the
 * local point triple and the 0x20-byte projection scratch.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderEffectSlotQuads(void) {
  s32 point[3];
  u8 scratch[0x20];
  POLY_G4* prim;
  u8* work;
  s16* angles;
  s16* fields;
  u16* screen;
  u16* indices;
  u8* grey;
  u16 i;
  u16 tpage;

  func_801AFE18(scratch);
  screen = PSX_PTR(u16, 0x800E686Cu);
  angles = PSX_PTR(s16, 0x800E595Cu);
  i = 0;
  fields = PSX_PTR(s16, 0x800E5960u);
  for (; i < 0x1E2; i++) {
    work = workPointerCell;
    point[0] = *(s32*)(work + 0x34) + (*angles << 5);
    point[1] = *(s32*)(work + 0x38) + (fields[-1] << 5);
    point[2] = *(s32*)(work + 0x3C) + (fields[0] << 13) + 0x2000000;
    func_801AFF04(point, screen);
    angles += 4;
    fields += 4;
    screen += 2;
  }
  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(1, 0xC);
  indices = PSX_PTR(u16, 0x800E6FF4u);
  grey = PSX_PTR(u8, 0x800E7FF4u);
  screen = PSX_PTR(u16, 0x800E686Cu);
  for (i = 0; i < 0x200; i++) {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[indices[0] * 2];
    prim->y0 = screen[indices[0] * 2 + 1];
    prim->x1 = screen[indices[1] * 2];
    prim->y1 = screen[indices[1] * 2 + 1];
    prim->x2 = screen[indices[2] * 2];
    prim->y2 = screen[indices[2] * 2 + 1];
    prim->x3 = screen[indices[3] * 2];
    prim->y3 = screen[indices[3] * 2 + 1];
    prim->r0 = prim->g0 = prim->b0 = grey[indices[0]];
    prim->r1 = prim->g1 = prim->b1 = grey[indices[1]];
    prim->r2 = prim->g2 = prim->b2 = grey[indices[2]];
    prim->r3 = prim->g3 = prim->b3 = grey[indices[3]];
    indices += 4;
    GpuAppendPrim(1, 0x24);
  }
}
