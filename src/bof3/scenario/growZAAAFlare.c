#include "bof3/scenario/scena00_internal.h"

/* @source 0x801F7EE0
 * @behavior Advances the scratch work object's entry-effect handler: re-reads
 * the published work-object pointer cell at 0x1F800044 and emits six
 * renderEntryFlare draws, the first from that object's word at offset 0x18 with
 * (0x200, 0, 0) and the second from the word at offset 0x1C with (0x71, 0,
 * 0x8E3), then four byte draws, from the object's bytes at offsets 0x0B, 0x08,
 * 0x0A and 0x06 with (0x155, 0, 0x200), (0xE3, 0, 0xE38), (0x31C, 0, 0x555)
 * and (0x238, 0, 0xAAA); after that it adds 8 to the byte at offset 0x06 and,
 * once that byte reads exactly 0x10 or exactly 0x60, queues frontend cue 0x20E,
 * the second of the two branches also setting the object's dispatch byte at
 * offset 0x01 to 7. Takes no arguments and returns nothing; the address is
 * entry 6 (word at 0x801FC9C4) of the per-frame handler table at 0x801FC9AC
 * indexed by byte 0x01 of that work object.
 * @status exact
 * @match 100.00
 * @residual none
 */
void growZAAAFlare(void) {
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x18), 0x200, 0, 0);
  renderEntryFlare(*(s32 *)(scratchpadWorkPointer + 0x1C), 0x71, 0, 0x8E3);
  renderEntryFlare(scratchpadWorkPointer[0x0B], 0x155, 0, 0x200);
  renderEntryFlare(scratchpadWorkPointer[0x08], 0xE3, 0, 0xE38);
  renderEntryFlare(scratchpadWorkPointer[0x0A], 0x31C, 0, 0x555);
  renderEntryFlare(scratchpadWorkPointer[0x06], 0x238, 0, 0xAAA);
  scratchpadWorkPointer[0x06] += 8;
  if (scratchpadWorkPointer[0x06] == 0x10) {
    game_queue_frontend_cue(0x20E);
  }
  if (scratchpadWorkPointer[0x06] == 0x60) {
    game_queue_frontend_cue(0x20E);
    scratchpadWorkPointer[1] = 7;
  }
}
