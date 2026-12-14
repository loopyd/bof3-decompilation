#include "bof3/scenario/scena00_internal.h"

/* @source 0x801F7C34
 * @behavior Advances the scratch work object's entry-effect handler: re-reads
 * the published work-object pointer cell at 0x1F800044 and emits two
 * renderEntryFlare draws, the first from that object's word at offset 0x18 with
 * (0x200, 0, 0) and the second from the word at offset 0x1C with (0x71, 0,
 * 0x8E3), then a third draw from the object's byte at offset 0x0B with
 * (0x155, 0, 0x200); it then adds 0x10 to that byte at offset 0x0B and, once
 * the byte reads 0x60, queues frontend cue 0x20E and sets the object's
 * dispatch byte at offset 0x01 to 4. Takes no arguments and returns nothing;
 * the address is entry 3 of the per-frame handler table at 0x801FC9AC indexed
 * by byte 0x01 of that work object.
 * @status exact
 * @match 100.00
 * @residual none
 */
void growZ200Flare(void) {
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x18), 0x200, 0, 0);
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x1C), 0x71, 0, 0x8E3);
  renderEntryFlare(scratchpadWorkPointer[0x0B], 0x155, 0, 0x200);
  scratchpadWorkPointer[0x0B] += 0x10;
  if (scratchpadWorkPointer[0x0B] == 0x60) {
    game_queue_frontend_cue(0x20E);
    scratchpadWorkPointer[1] = 4;
  }
}
