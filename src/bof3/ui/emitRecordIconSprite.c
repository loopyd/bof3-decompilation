#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

typedef struct RecordIconTile {
  u8 u;
  u8 v;
  u8 clutX;
  u8 clutY;
} RecordIconTile;

/* Four-byte-stride icon tile table of this overlay. */
extern RecordIconTile D_801DAEDC[]; /* @source 0x801DAEDC @kind table */

/* @source 0x801D8F8C
 * @behavior Emits one 0x28 by 0x30 icon sprite at (x, y) from the tile table
 *           D_801DAEDC, called by renderFieldRecordRow with the record's icon
 *           kind and mode zero. GetGraphType selects the draw-mode texture
 *           page, taking 0x2E when the first query answers 1 or the second
 *           answers 2 and 0x1E otherwise; the page is installed with dfe 0,
 *           dtd 1 and no texture window, and that 0xC-byte draw-mode packet
 *           is appended at ordering-table slot 1. SetSprt then initialises the
 *           0x14-byte sprite at the advanced cursor. The mode byte makes all
 *           three colour bytes 0x80 when it is zero, all three 0x30 when it
 *           is one, and red 0x40, green 0x40 and blue 0x80 for any other
 *           value. The entry kind of the four-byte-stride tile table gives
 *           the cell u and v at offsets 0 and 1 and the CLUT word as
 *           ((clutY + 0x1E0) << 6) | (clutX >> 4) from offsets 2 and 3; the
 *           two coordinates fill sprite x and y and the sprite is appended at
 *           slot 1 as 0x14 bytes. The 0x30-byte frame keeps $s0 through $s4
 *           and $ra across those calls. Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitRecordIconSprite(s32 x, s32 y, s32 kind, s32 mode) {
  SPRT *sprite;
  RecordIconTile *tile;
  u32 colorMode;
  s32 tpage;

  tile = &D_801DAEDC[kind & 0xFF];

  if (GetGraphType() == 1) {
    tpage = 0x2E;
  } else if (GetGraphType() == 2) {
    tpage = 0x2E;
  } else {
    tpage = 0x1E;
  }

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  appendRenderPrim(1, 0xC);

  sprite = (SPRT *)g_PrimCursor;
  SetSprt(sprite);

  colorMode = mode & 0xFF;
  if (colorMode == 0) {
    sprite->b0 = 0x80;
    sprite->g0 = 0x80;
    sprite->r0 = 0x80;
  } else if (colorMode == 1) {
    sprite->b0 = 0x30;
    sprite->g0 = 0x30;
    sprite->r0 = 0x30;
  } else {
    sprite->g0 = 0x40;
    sprite->r0 = 0x40;
    sprite->b0 = 0x80;
  }

  sprite->x0 = x;
  sprite->y0 = y;
  sprite->u0 = tile->u;
  sprite->v0 = tile->v;
  sprite->clut = ((tile->clutY + 0x1E0) << 6) | (tile->clutX >> 4);
  sprite->w = 0x28;
  sprite->h = 0x30;
  appendRenderPrim(1, 0x14);
}
