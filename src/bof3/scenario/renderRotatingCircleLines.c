#include "bof3/scenario/scena00_internal.h"
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 @kind function */

void func_801AFE18(void* arg0); /* @source 0x801AFE18 */
void func_801AFFD8(const void* arg0, void* arg1, void* arg2); /* @source 0x801AFFD8 */
s32 func_801786E8(s32 arg0); /* @source 0x801786E8 */

/* @source 0x801F9F8C
 * @behavior Rotating circle chord emitter. It takes the scratch work object's
 * cursor triple at arg0, a byte mode in the low byte of arg3 and an x offset
 * in arg2, and starts by arming the sprite draw mode: GetTPage(0, 0, 0x3C0,
 * 0x100) yields the texture page, SetDrawMode takes it at g_PrimCursor with
 * both dfe and dtd zero, and the body links the work cursor words through the
 * shared grid-cell primitive linker linkGridPrimitive with the sign-extended mode
 * and size class 0x0C. It passes projection scratch to
 * func_801AFE18, projects the cursor triple through func_801AFF04 into the
 * local screen pair, seeds a local size pair with 0x50 in both halfwords and
 * hands it with the same cursor to func_801AFFD8 so the converted pair lands
 * in the second local pair. The signed low halfword of that converted pair is
 * the circle radius: the pass walks the row counter from the negated radius
 * up to and including the radius. Each row computes the half chord through
 * func_801786E8 from the radius squared minus the row squared, reloads the
 * primitive cursor, stamps it through func_8017AA80 (SetLineF2) and marks it
 * semi-transparent, then writes a horizontal LINE_F2 chord: y0 and y1 are the
 * projected y plus the row, x0 is that row's projected x plus the sine sample
 * of the running angle shifted down by 8 plus the alternating offset minus the
 * half chord, and x1 is the half chord plus the same centre x term; the colour
 * bytes are cleared. Each chord is linked through linkGridPrimitive with the work
 * cursor words, the sign-extended mode and size class 0x10, the offset is
 * negated for the next row, the running angle seed advances by (rand() & 0xFF)
 * and the row counter increments. Takes four arguments, returns nothing, and
 * its 0xA0-byte frame keeps $ra and $s0-$s7 over the screen pair at 0x18,
 * the size pair at 0x20, the converted pair at 0x28 and the projection scratch
 * at 0x30. The five callers pass work+0x34, 0x20, 8 and a mode of 0 or 4.
 *
 * Name evidence: the per-row body is the horizontal chord of a circle -
 * func_801786E8 of the radius squared minus the row squared. Both endpoints
 * use mathSineFixed at the same angle, and the offset alternates sign each row.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatingCircleLines(u8* words, s32 unused, s32 offset, s32 mode) {
  u16 screen[4];
  u16 sizeIn[4];
  u16 dxy[4];
  u8 scratch[0x40];
  LINE_F2* prim;
  s16 row;
  u16 radius;
  u8 drawMode;
  u8 lineMode;
  s32 half;
  u16 angle;
  u32 seed;

  drawMode = mode;
  mode = GetTPage(0, 0, 0x3C0, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, mode, 0);
  linkGridPrimitive(*(s32*)(words + 0), *(s32*)(words + 4), (s8)drawMode, 0xC);
  func_801AFE18(scratch);
  func_801AFF04(words, screen);
  sizeIn[1] = 0x50;
  sizeIn[0] = 0x50;
  func_801AFFD8(words, sizeIn, dxy);
  lineMode = drawMode;
  seed = rand() & 0xFFF;
  radius = dxy[0];
  row = -radius;
  if (row <= (s16)radius) {
    do {
      half = func_801786E8((s16)radius * (s16)radius - row * row);
      prim = (LINE_F2*)g_PrimCursor;
      func_8017AA80((u32)prim);
      SetSemiTrans(prim, 1);
      angle = seed & 0xFFFF;
      prim->x0 = (offset + (screen[0] + ((mathSineFixed(angle) << 4) >> 12))) - half;
      prim->x1 = half + (offset + (screen[0] + ((mathSineFixed(angle) << 4) >> 12)));
      prim->y0 = prim->y1 = screen[1] + row;
      prim->r0 = 0;
      prim->g0 = 0;
      prim->b0 = 0;
      linkGridPrimitive(*(s32*)(words + 0), *(s32*)(words + 4), (s8)lineMode, 0x10);
      offset = -offset;
      seed += rand() & 0xFF;
      row++;
      radius = dxy[0];
    } while (row <= (s16)dxy[0]);
  }
}
