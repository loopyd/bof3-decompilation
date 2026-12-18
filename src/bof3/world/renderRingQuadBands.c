#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared flat-quad primitive initialiser at 0x8017A9A4: it writes the packet
 * header and primitive code of the POLY_F4 the ring drawer fills. No map symbol
 * names it, so the tag carries its address. */
extern void func_8017A9A4(void* primitive); /* @source 0x8017A9A4 */

/* @source 0x801F31A0
 * @behavior Work-record ring band drawer called by every state handler of this
 *           overlay with the record base published in D_801F44A0. It opens the
 *           drawing environment with the texture page GetTPage(0, 2, 0x3C0, 0)
 *           through SetDrawMode on the shared primitive cursor and appends the
 *           0xC-byte draw-mode packet. It then walks sixteen ring steps over
 *           the ring points at +0x2C, tracking the running minimum and maximum
 *           of the ring y halfwords (seeded at 0xF0 and zero) and drawing one
 *           semi-transparent flat quad per step through func_8017A9A4: the
 *           two vertices at the current and next ring points (index (i + 1)
 *           masked with 0xF) carry their ring x and y halfwords, and the two
 *           opposite vertices share the x coordinate 0x140 when the record
 *           halfword at +0x28 reads below the signed average of the two ring x
 *           values, otherwise zero. Every vertex colour takes the record byte
 *           at +0x23 and each quad appends as the 0x18-byte flat quad. After
 *           the loop it draws two semi-transparent tiles through SetTile: the
 *           first spans x 0 to 0x140 and y 0 to the tracked minimum, the
 *           second spans x 0 to 0x140 and y from the tracked maximum to 0xF0
 *           minus that maximum, both filled with the same record byte at +0x23
 *           and appended as 0x10-byte tiles. Takes the record base as its only
 *           argument and returns nothing; its 0x40-byte frame holds $ra at
 *           0x3C and $s0..$s6 at 0x20..0x38.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRingQuadBands(u8* record) {
  POLY_F4* prim;
  TILE* tile;
  s32 i;
  s32 next;
  s16 minY;
  s16 maxY;
  s16 y;
  u8* ring;
  u8* nextRing;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 2, 0x3C0, 0), 0);
  appendRenderPrim(1, 0xC);
  maxY = 0;
  minY = 0xF0;
  i = 0;
  do {
    next = (i + 1) & 0xF;
    ring = record + (u8)i * 4;
    y = *(s16*)(ring + 0x2E);
    if (maxY < y) {
      maxY = y;
    }
    if (y < minY) {
      minY = y;
    }
    prim = (POLY_F4*)g_PrimCursor;
    func_8017A9A4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = *(u16*)(ring + 0x2C);
    prim->y0 = prim->y1 = *(u16*)(ring + 0x2E);
    nextRing = record + next * 4;
    prim->x2 = *(u16*)(nextRing + 0x2C);
    prim->y2 = prim->y3 = *(u16*)(nextRing + 0x2E);
    if (*(s16*)(record + 0x28) <
        ((*(s16*)(ring + 0x2C) +
          *(s16*)(nextRing + 0x2C)) >> 1)) {
      prim->x1 = prim->x3 = 0x140;
    } else {
      prim->x1 = prim->x3 = 0;
    }
    prim->r0 = prim->g0 = prim->b0 = record[0x23];
    appendRenderPrim(1, 0x18);
    i++;
  } while ((u8)i < 0x10u);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  SetSemiTrans(tile, 1);
  tile->x0 = 0;
  tile->y0 = 0;
  tile->w = 0x140;
  tile->h = minY;
  tile->r0 = tile->g0 = tile->b0 = record[0x23];
  appendRenderPrim(1, 0x10);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  SetSemiTrans(tile, 1);
  tile->x0 = 0;
  tile->y0 = maxY;
  tile->w = 0x140;
  tile->h = 0xF0 - maxY;
  tile->r0 = tile->g0 = tile->b0 = record[0x23];
  appendRenderPrim(1, 0x10);
}
