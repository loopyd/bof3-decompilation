#include "bof3/bof3.h"

/* Projected tile-quad emitter of this overlay, lifted in this target as
 * renderProjectedTileQuads: projects eight textured quads from the packed
 * vertex table and links them through the shared packet linker.
 */
void renderProjectedTileQuads(s16 position, s32 texturePage, s32 index);

/* @source 0x801F3AA4
 * @behavior Emits two batches of eight textured tiles by invoking the tile
 * emitter at 0x801F3AE4 twice: position 0x400 with texture page 0x848000 and
 * index 0x10, then position 0xC00 with texture page 0x888000 and index 0x11.
 * Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTileBatchPair(void) {
  renderProjectedTileQuads(0x400, 0x848000, 0x10);
  renderProjectedTileQuads(0xC00, 0x888000, 0x11);
}
