#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Projection helpers of the resident game overlay. */
void func_801AFE18(void);
void func_801AFF04(const void* arg0, void* arg1);
void stampPrimitiveHeader(void* arg0);
void appendRenderPrim(u8 arg0, u8 arg1);

extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern s32 D_801FA2C0[][8]; /* @source 0x801FA2C0 @kind table */
extern s32 D_801FA2C4[]; /* @source 0x801FA2C4 @kind data */
extern s32 D_801FA2C8[]; /* @source 0x801FA2C8 @kind data */
extern s32 D_801FA2D0[]; /* @source 0x801FA2D0 @kind data */
extern s32 D_801FA2D4[]; /* @source 0x801FA2D4 @kind data */
extern s32 D_801FA2D8[]; /* @source 0x801FA2D8 @kind data */

/* @source 0x801F75BC
 * @behavior Draws the five translucent Gouraud segments of the overlay segment
 *           key table at 0x801FA2C0. It arms the draw mode with
 *           GetTPage(0, 1, 0x3C0, 0), SetDrawMode on g_PrimCursor with dfe 0
 *           and dtd 1, appendRenderPrim(1, 0xC) and the projection setup call at
 *           0x801AFE18, then walks the five 0x20-byte records: each record
 *           carries start/end word pairs at +0/+0x10, +4/+0x14 and +8/+0x18, and
 *           the body lerps each pair by its first masked byte fraction over 16
 *           with an arithmetic shift, projects the record start point and the
 *           lerped point through func_801AFF04 into the two endpoint slots of a
 *           LINE_G2 stamped by stampPrimitiveHeader and marked semi-transparent, and
 *           sets the endpoint colours from the second masked byte intensity and
 *           bit 0 of the shared frame counter D_80143E6C: first endpoint r/g are
 *           (0x80 + 4 * parity) * intensity >> 8 and the second endpoint r/g
 *           are (4 * parity) * intensity >> 8, with blue half of red on each.
 *           Each 0x14-byte line is queued by appendRenderPrim(1, 0x14) and the
 *           loop stops once the byte counter reaches 5. It takes two unsigned
 *           byte arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderSegmentKeyLines(u8 fraction, u8 intensity) {
  LINE_G2* line;
  u16 tpage;
  VECTOR point;
  u32 parity;
  u8 i;

  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  appendRenderPrim(1, 0xC);
  func_801AFE18();
  i = 0;
  do {
    line = (LINE_G2*)g_PrimCursor;
    stampPrimitiveHeader(line);
    SetSemiTrans(line, 1);
    point.vx = ((D_801FA2D0[i * 8] - D_801FA2C0[i][0]) * fraction >> 4) +
        D_801FA2C0[i][0];
    point.vy = ((D_801FA2D4[i * 8] - D_801FA2C4[i * 8]) * fraction >> 4) +
        D_801FA2C4[i * 8];
    point.vz = ((D_801FA2D8[i * 8] - D_801FA2C8[i * 8]) * fraction >> 4) +
        D_801FA2C8[i * 8];
    func_801AFF04(&D_801FA2C0[i][0], &line->x0);
    func_801AFF04(&point, &line->x1);
    parity = (D_80143E6C & 1) << 2;
    line->r0 = (u8)(((parity + 0x80) * intensity) >> 8);
    line->g0 = (u8)(((parity + 0x80) * intensity) >> 8);
    line->r1 = (u8)((parity * intensity) >> 8);
    line->g1 = (u8)((parity * intensity) >> 8);
    line->b0 = (u8)(((parity + 0x80) * intensity) >> 8) >> 1;
    line->b1 = (u8)((parity * intensity) >> 8) >> 1;
    appendRenderPrim(1, 0x14);
    i++;
  } while (i < 5);
}
