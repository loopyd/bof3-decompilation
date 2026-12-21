#include "bof3/world/area00813_internal.h"
void drawEncodedTextAt(s32 x, s32 y, s32 arg2, u32 arg3, u32 arg4); /* @source 0x8014F800 */
void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2, const void* arg3); /* @source 0x8014FF0C */

/* @behavior draws one local frame, formats the single-byte world value into the
 * shared UI text buffer, then queues the matching local label.
 * @source 0x801F3D18
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawFlagStatus(void) {
  char* text_buffer;
  u8    value;

  renderPanelStrip(200, 0xa0, 0x22, 0x14, 1u);
  value = D_80146867;
  text_buffer = (char*)D_80145AD4;
  sprintf(text_buffer, (const char*)selectThresholdStatus, value);
  drawTextBufferAt(0xd1, 0xa3, 0, text_buffer);
}
