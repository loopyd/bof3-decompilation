#include "bof3/bof3.h"
#include "gpu/prim.h"

extern s32 D_801F53A0; /* @source 0x801F53A0 @kind data */
extern s32 D_801F53A4; /* @source 0x801F53A4 @kind data */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
void prepareCursorPrimitive(TILE_1* arg0); /* @source 0x8017AA30 */
s32 func_801786E8(s32 arg0);

/* @source 0x801F3394
 * @behavior Overlay dotted circle-outline draw stage: it sets the 0x380/0x100
 *           texture page draw mode at the current primitive cursor and links
 *           that 0xC-byte packet through the shared grid-cell linker
 *           linkGridPrimitive with the target-local word pair at
 *           0x801F53A0/0x801F53A4 as its two coordinates. It takes the signed
 *           quarter of the record +0x4 reach halfword as the circle radius
 *           and, when that radius is not negative, walks the row from the
 *           negated radius up through the radius. Every row asks the shared
 *           half-chord helper func_801786E8 for the square-root term of the
 *           radius squared minus the row squared, stamps a one-pixel TILE_1
 *           at the primitive cursor through prepareCursorPrimitive, marks it
 *           semi-transparent, places it at the record +0x0 halfword plus the
 *           half chord in x and the record +0x2 halfword plus the row in y
 *           with 0x40 in the red, green and blue bytes, and links that
 *           0xC-byte packet. It then copies the packet to the next cursor
 *           cell, rewrites only its x to the record x minus the half chord,
 *           links it the same way, and continues until the row passes the
 *           radius. Finally it restores the same texture page draw mode with
 *           its own 0xC-byte linked packet. Takes the record pointer and
 *           returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialCircleOutline(u8* point) {
  TILE_1* tile;
  s16 bound;
  s16 row;
  s32 chord;
  s32 radiusSquared;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x380, 0x100), 0);
  linkGridPrimitive(D_801F53A0, D_801F53A4, 4, 0xC);
  bound = ((s16)FIELD_REF(u16, point, 0x4u)) >> 2;
  row = -bound;
  if (row <= bound) {
    radiusSquared = bound * bound;
    do {
      chord = func_801786E8(radiusSquared - row * row);
      tile = (TILE_1*)g_PrimCursor;
      prepareCursorPrimitive(tile);
      SetSemiTrans(tile, 1);
      FIELD_REF(s16, tile, 0x8u) = FIELD_REF(u16, point, 0x0u) + chord;
      FIELD_REF(s16, tile, 0xAu) = FIELD_REF(u16, point, 0x2u) + row;
      FIELD_REF(u8, tile, 0x4u) = 0x40;
      FIELD_REF(u8, tile, 0x5u) = 0x40;
      FIELD_REF(u8, tile, 0x6u) = 0x40;
      linkGridPrimitive(D_801F53A0, D_801F53A4, 4, 0xC);
      tile++;
      *tile = tile[-1];
      FIELD_REF(s16, tile, 0x8u) = FIELD_REF(u16, point, 0x0u) - chord;
      linkGridPrimitive(D_801F53A0, D_801F53A4, 4, 0xC);
      row++;
    } while (row <= bound);
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x380, 0x100), 0);
  linkGridPrimitive(D_801F53A0, D_801F53A4, 4, 0xC);
}
