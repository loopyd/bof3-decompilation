#include "bof3/battle/battle03_internal.h"

/* @source 0x801E64B4
 * @behavior Second handler of the 0x801D0F20 queued-slot byte +0x01 dispatch
 * table and the fade-in mirror of the 0x801E65F8 twin: it subtracts the current
 * queued slot word +0x0C from the shared 0x8014932C halfword channel (the twin
 * adds it), opens the 0x3C0 texture page draw mode and emits the 0x0B colour
 * tile built from the slot level word +0x10 -- the level replicated into all
 * three 5-bit channels while the 0x80146374 progress byte is below 3, and only
 * its red channel otherwise. It then publishes mode 2 at 0x80149333, steps the
 * slot level up by 8 (the twin steps it down) and counts down the slot byte
 * +0x09; once that countdown expires it advances the slot state byte +0x01 and
 * re-arms the countdown at 2 (the twin clears the queued slot instead).
 * @status partial
 * @match 92.59
 * @residual The build moves the ra save from before the slot word load into
 * the halfword load delay, replacing a nop. Four branch or jump targets shift
 * by one word; 75/81 instructions match, 320 of 324 bytes built.
 */
void renderSlotTileRearm(void) {
  Battle03QueuedSlot* slot;
  s32 level;
  u16 page;
  const s32* decrement = &queuedSlotState->unk_0c;
  const s32 textureX = 0x3c0;

  D_8014932C -= *decrement;
  page = GetTPage(0, 0, textureX, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0x0c);
  if (actingBattlerIndex < 3u) {
    level = queuedSlotState->unk_10;
    drawColorTilePrim(0, 0, 0x0b, (u16)((level << 10) + (level << 5) + level),
                      1);
  } else {
    drawColorTilePrim(0, 0, 0x0b, (queuedSlotState->unk_10 << 10) & 0xfc00, 1);
  }
  slot = queuedSlotState;
  D_80149333 = 2;
  slot->unk_10 = slot->unk_10 + 8;
  if (slot->unk_09 != 0) {
    slot->unk_09 = slot->unk_09 - 1;
  } else {
    slot->unk_01++;
    queuedSlotState->unk_09 = 2;
  }
}
