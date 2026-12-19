#include "bof3/ui/shop00_internal.h"

/* The texture id sits at task offset 0x10, past the shared 8-byte PanelTask
 * prefix, so it is reached through a byte pointer at the original offset; its
 * role is recovered only as far as selecting the resolveTextHandle handle. */
/* @source 0x801E2808
 * @behavior panel handler at entry 0 of the handler table panelTaskStripTable, which
 *           dispatchPanelTaskHandler dispatches with panel task byte 2: calls the handler
 *           panelField6HandlerTable[shopPanelRoot->state] selected by the panel
 *           task root state byte with no arguments (framed jalr), then draws
 *           the shop panel strip through renderPanelStrip with the same task
 *           root's x and field-6 halfwords, the constants 0x118 and 0x13 and
 *           the main-RAM CLUT-bank byte clutBank. When the signed halfword at
 *           task offset 0x10 is nonzero it submits a texture through
 *           drawEncodedTextAt at (x + 7, y + 3) with the constants 0 and 0xFF and
 *           the handle resolveTextHandle of that id masked to 16 bits, and for the
 *           ids 0x36, 0x49, 0x4A and 0x52 it submits a second texture at the
 *           same position with the handle resolveTextHandle(0xF).
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The offset-0x10 accesses are load-bearing shapes. Testing the field on its
 * own expression and masking a fresh read for the handle argument reproduces
 * the original signed load, argument copy and delay-slot mask; binding the
 * guard's value to one local first measured 69/80 with an extra unsigned
 * reload, and a 32-bit local measured 67/80 at 312 bytes.
 */
void renderStripSubmitTexture(void) {
  s16 textureId;

  panelField6HandlerTable[shopPanelRoot->state]();
  renderPanelStrip(shopPanelRoot->x, shopPanelRoot->field_06, 0x118, 0x13, clutBank);
  if (*((s16*)((u8*)((u8*)shopPanelRoot) + 0x10)) != 0) {
    drawEncodedTextAt((s16)(shopPanelRoot->x + 7), (s16)(shopPanelRoot->field_06 + 3), 0,
                  0xFF,
                  resolveTextHandle((u16)*((s16*)((u8*)((u8*)shopPanelRoot) + 0x10))));
    textureId = *((s16*)((u8*)((u8*)shopPanelRoot) + 0x10));
    if (textureId == 0x36 || (u16)(textureId - 0x49) < 2 || textureId == 0x52) {
      drawEncodedTextAt((s16)(shopPanelRoot->x + 7), (s16)(shopPanelRoot->field_06 + 3),
                    0, 0xFF, resolveTextHandle(0xF));
    }
  }
}
