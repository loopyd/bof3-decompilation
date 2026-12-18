#include "bof3/bof3.h"

/* Projected tile-quad emitter of this overlay, lifted in this target as
 * renderProjectedTileQuads: it projects eight textured quads from the packed
 * vertex table and links them through the shared packet linker.
 */
void renderProjectedTileQuads(s16 position, s32 texturePage, s32 index);

/* @source 0x801F39E0
 * @behavior Overlay step handler, entry 3 of the five-handler work-byte-+0x02
 * run based at 0x801F4D80 that the byte-+0x02 dispatcher
 * callWorkStepTable2 indexes. It reads the scratch work record byte +0x09 as
 * a scroll column and emits two batches of eight textured tiles through the
 * tile emitter renderProjectedTileQuads: position 0x400 with texture page
 * 0x858000 minus (column << 12) and index 0x10, then position 0xC00 with
 * texture page 0x878000 plus (column << 12) and index 0x11. It then increments
 * the work byte +0x09 and, once that advanced byte reaches 0x11, increments
 * the record dispatch state byte +0x02 and clears work byte +0x09, re-reading
 * the scratchpad pointer cell 0x1F800044 for each access. The function has a
 * 0x18-byte frame keeping the return address at +0x10, takes no arguments and
 * returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTilePagesScroll(void) {
  u8** slots;
  u8 column;

  slots = SPAD_PTR_TABLE(u8);
  column = slots[0x11][0x09];
  renderProjectedTileQuads(0x400, 0x858000 - (column << 12), 0x10);
  slots = SPAD_PTR_TABLE(u8);
  column = slots[0x11][0x09];
  renderProjectedTileQuads(0xC00, 0x878000 + (column << 12), 0x11);
  slots = SPAD_PTR_TABLE(u8);
  slots[0x11][0x09]++;
  slots = SPAD_PTR_TABLE(u8);
  if (slots[0x11][0x09] >= 0x11) {
    slots[0x11][0x02]++;
    slots = SPAD_PTR_TABLE(u8);
    slots[0x11][0x09] = 0;
  }
}
