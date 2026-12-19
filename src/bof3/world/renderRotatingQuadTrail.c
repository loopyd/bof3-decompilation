#include "bof3/bof3.h"
#include "gpu/prim.h"

typedef struct TrailWordBytes {
  u8 bytes[4];
} TrailWordBytes;

typedef struct QuadTrailScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} QuadTrailScreenPoint;

/* Shared rotation pair of the main executable: 12-bit angle samples. */
s32 mathCosineFixed(s32 arg0);
s32 mathSineFixed(s32 arg0);

/* Shared projector of the main executable: projects the three-word point at
 * arg0 into the halfword pair at arg1. */
void func_801AFF04(const void* arg0, void* arg1);

/* Shared vector helper of the main executable: transforms the vector at arg0
 * in place and returns its value; arg1 is the same vector in this body. */
s32 func_80178818(void* arg0, void* arg1);

/* Shared length helper of the main executable: returns the length of the
 * vector value handed as arg0. */
s32 func_801786E8(s32 arg0);

void appendRenderPrim(u8 arg0, u8 arg1);

/* @source 0x801F2FB8
 * @behavior Draws a 32-pass rotating quad trail from one 0x4BC-byte record of
 *           the rotating-quad table at 0x800E4800. It reads the record angle at
 *           0x10, extent at 0x12 and alpha at 0x14, builds the first point from
 *           the record words at 0x00/0x04/0x08 with the extent rotated by that
 *           angle through mathCosineFixed and mathSineFixed shifted down by four,
 *           projects it through func_801AFF04 and copies that projected pair to
 *           the second screen entry. Each pass takes a POLY_G4 from
 *           g_PrimCursor, seeds it with SetPolyG4 and semi-transparency on,
 *           copies the two screen entries into the first two corners, clamps the
 *           current alpha byte to 0..0xFF, decrements the angle by 0x20 and
 *           writes that alpha into the first two colour triplets. It then
 *           raises the point z by 0x70000, copies the point into the delta
 *           vector, raises the extent by 0x18, rebuilds the point x/y at the
 *           new angle and extent, turns the difference into a vector whose z is
 *           zero, resets the point z to the record word at 0x08, hands that
 *           delta to func_80178818 and its returned value to func_801786E8 and
 *           accumulates the returned length. A perpendicular is formed as
 *           (-delta.vy, delta.vx, 0), and the two remaining corners are the new
 *           point offset plus and minus ((accumulated length *
 *           mathSineFixed(0x40)) / mathCosineFixed(0x80)) scaled perpendicular
 *           shifted down by twelve, projected through func_801AFF04 into the
 *           two screen entries. The body copies those screen entries into
 *           corners 2 and 3, drops the alpha by four and clamps it to 0..0xFF,
 *           writes it into the last two colour triplets, queues the 0x24-byte
 *           packet under ordering-table slot 1 and repeats until 32 passes have
 *           run. Takes one record pointer and returns nothing. Roles of the
 *           record words beyond their offsets and the shared helpers stay
 *           described by address.
 * @flags -O2 -Wa,--expand-div
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatingQuadTrail(
    u8* record) {
  VECTOR point;
  VECTOR delta;
  VECTOR corner;
  QuadTrailScreenPoint screen[2];
  u32 unusedFrameSlot[2];
  POLY_G4* prim;
  u16 extent;
  u16 alpha;
  s16 angle;
  s32 total;
  u8 i;

  (void)unusedFrameSlot;
  extent = *(u16*)(record + 0x12);
  angle = *(s16*)(record + 0x10);
  alpha = *(u16*)(record + 0x14);
  point.vx = *(s32*)(record + 0) +
             (((s16)extent * mathCosineFixed((s16)angle)) >> 4);
  point.vy = *(s32*)(record + 4) +
             (((s16)extent * mathSineFixed((s16)angle)) >> 4);
  point.vz = *(s32*)(record + 8);
  total = 0;
  i = 0;
  func_801AFF04(&point, &screen[0]);
  *(TrailWordBytes*)&screen[1] = *(TrailWordBytes*)&screen[0];

  do {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = screen[1].x;
    prim->y1 = screen[1].y;
    if ((s16)alpha < 0) {
      alpha = 0;
    } else if ((s16)alpha >= 0x100) {
      alpha = 0xFF;
    }
    angle = (s16)(angle - 0x20);
    prim->r0 = alpha;
    prim->g0 = alpha;
    prim->b0 = alpha;
    prim->r1 = alpha;
    prim->g1 = alpha;
    prim->b1 = alpha;
    point.vz += 0x70000;
    delta = point;
    extent += 0x18;
    point.vx = *(s32*)(record + 0) +
               (((s16)extent * mathCosineFixed((s16)angle)) >> 4);
    point.vy = *(s32*)(record + 4) +
               (((s16)extent * mathSineFixed((s16)angle)) >> 4);
    point.vz = *(s32*)(record + 8);
    delta.vx = point.vx - delta.vx;
    delta.vy = point.vy - delta.vy;
    delta.vz = 0;
    total += func_801786E8(func_80178818(&delta, &delta));
    delta.vz = delta.vx;
    delta.vx = -delta.vy;
    delta.vy = delta.vz;
    delta.vz = 0;
    corner.vx =
        point.vx +
        ((((total * mathSineFixed(0x40)) / mathCosineFixed(0x80)) * delta.vx) >> 12);
    corner.vy =
        point.vy +
        ((((total * mathSineFixed(0x40)) / mathCosineFixed(0x80)) * delta.vy) >> 12);
    corner.vz = point.vz;
    func_801AFF04(&corner, &screen[0]);
    corner.vx =
        point.vx -
        ((((total * mathSineFixed(0x40)) / mathCosineFixed(0x80)) * delta.vx) >> 12);
    corner.vy =
        point.vy -
        ((((total * mathSineFixed(0x40)) / mathCosineFixed(0x80)) * delta.vy) >> 12);
    corner.vz = point.vz;
    func_801AFF04(&corner, &screen[1]);
    prim->x2 = screen[0].x;
    prim->y2 = screen[0].y;
    prim->x3 = screen[1].x;
    prim->y3 = screen[1].y;
    alpha = (u16)(alpha - 4);
    if ((s16)alpha < 0) {
      alpha = 0;
    } else if ((s16)alpha >= 0x100) {
      alpha = 0xFF;
    }
    prim->r2 = alpha;
    prim->g2 = alpha;
    prim->b2 = alpha;
    prim->r3 = alpha;
    prim->g3 = alpha;
    prim->b3 = alpha;
    appendRenderPrim(1, 0x24);
    i++;
  } while (i < 0x20);
}
