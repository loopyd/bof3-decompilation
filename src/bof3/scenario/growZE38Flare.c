#include "bof3/scenario/scena00_internal.h"

/* @source 0x801F7CF0
 * @behavior Emits the scratch work object's staged entry-effect draws:
 * re-reads the published work-object pointer cell at 0x1F800044 and passes
 * four renderEntryFlare draws in order, the first from that object's word at
 * offset 0x18 with (0x200, 0, 0), the second from the word at offset 0x1C with
 * (0x71, 0, 0x8E3), the third from the object's byte at offset 0x0B with
 * (0x155, 0, 0x200) and the fourth from the byte at offset 0x08 with
 * (0xE3, 0, 0xE38); it then advances that byte at offset 0x08 by 8 and, once
 * the byte reads exactly 0x60, queues frontend cue 0x20E and moves the object's
 * dispatch byte at offset 0x01 to 5. Takes no arguments and returns nothing;
 * the address is entry 4 of the per-frame handler table at 0x801FC9AC indexed
 * by byte 0x01 of that work object.
 * @status exact
 * @match 100.00
 * @residual none
 */
void growZE38Flare(void) {
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x18), 0x200, 0, 0);
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x1C), 0x71, 0, 0x8E3);
  renderEntryFlare(scratchpadWorkPointer[0x0B], 0x155, 0, 0x200);
  renderEntryFlare(scratchpadWorkPointer[0x08], 0xE3, 0, 0xE38);

  scratchpadWorkPointer[0x08] += 8;

  if (scratchpadWorkPointer[0x08] == 0x60) {
    game_queue_frontend_cue(0x20E);
    scratchpadWorkPointer[0x01] = 5;
  }
}
