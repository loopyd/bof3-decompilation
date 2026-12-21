#include "bof3/bof3.h"

/* Projected tile-quad emitter of this overlay, lifted in this target as
 * renderProjectedTileQuads: projects eight textured quads from the packed
 * vertex table and links them through the shared packet linker.
 */
void renderProjectedTileQuads(s16 position, s32 texturePage, s32 index);

/* Shared overlay state byte at 0x8014933B. Other overlays raise it to 1 and
 * clear it back to 0, and this step advances the dispatch state byte only
 * while it is nonzero.
 * @source 0x8014933B @kind data
 */
extern u8 overlayDrawMode;

/* @source 0x801F37F4
 * @behavior Overlay step handler, entry 0 of the five-handler work-byte-+0x02
 * run based at 0x801F4D80 that the byte-+0x02 dispatcher
 * callWorkStepTable2 indexes. It emits two
 * batches of eight textured tiles through the tile emitter at 0x801F3AE4:
 * position 0 with texture page 0x858000 and index 0, then position 0x800 with
 * texture page 0x878000 and index 1. While the shared overlay state byte at
 * 0x8014933B is nonzero it then advances the scratch work record's dispatch
 * state byte +0x02 by one and clears that record's byte +0x09, re-reading the
 * scratchpad pointer cell 0x1F800044 for the second store. The function has a
 * 0x18-byte frame keeping the return address at +0x10, takes no arguments and
 * returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTexturedTileBatches(
    void) {
  u8** slots;

  renderProjectedTileQuads(0, 0x858000, 0);
  renderProjectedTileQuads(0x800, 0x878000, 1);
  if (overlayDrawMode != 0) {
    slots = SPAD_PTR_TABLE(u8);
    slots[0x11][2]++;
    slots[0x11][9] = 0;
  }
}
