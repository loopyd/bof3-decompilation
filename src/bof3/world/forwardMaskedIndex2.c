#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Same-target primitive append helper, declared the way the sibling sources
 * renderEntriesAngleShade.c
 * and drawFlatQuadStrip.c declare it: it links the primitive packet the
 * cursor publishes into the ordering-table cell list and advances the cursor
 * by the passed size. */
void appendRenderPrim(u32 ot_index, u32 primitive_size);

/* @source 0x801F3198
 * @behavior Overlay draw-mode arming helper. It stamps the draw-mode packet
 *           published at the shared primitive cursor g_PrimCursor through
 *           SetDrawMode for the texture page GetTPage(0, mode & 0xFF,
 *           0x3C0, 0) - page origin x 0x3C0, y 0, with the low byte of the
 *           passed mode as the page attribute bits - with both dither fields
 *           clear and no window rect, then appends the 0xC-byte draw-mode
 *           packet through appendRenderPrim under ordering-table slot 1. The
 *           two in-payload callers, the trail-draw handlers 0x801F31EC and
 *           0x801F36E8, arm the page before their trail draws, and the glyph
 *           banner sources arm it with modes 0, 1 and 2. Returns nothing.
 *
 *           Naming evidence: the target's own symbols.txt already names this
 *           address forwardMaskedIndex and the target splat labels the glabel
 *           forwardMaskedIndex at 0x801F3198; the payload callers 0x801F31EC
 *           and 0x801F36E8 and the glyph banner externs agree on the s32 mode
 *           parameter the byte evidence shows masked into the GetTPage
 *           attribute bits. The file carries the numeric suffix because
 *           emi/world04/area170/13 claims the unsuffixed path for its own
 *           different-bodied forwardMaskedIndex at 0x801F3838, the same
 *           arrangement the addCountdownDecrementCall pair uses.
 *
 *           Shape evidence: the same-target siblings renderEntriesAngleShade
 *           and drawEffectEntryPass arm the same g_PrimCursor packet with the
 *           same five-argument SetDrawMode and 0xC-byte appendRenderPrim
 *           packet; this body is that pattern with the mode-driven page
 *           attribute bits and no projection walk. The 84-byte span is a
 *           single-block leaf whose row starts at its own glabel, so the
 *           carve and data levers are declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardMaskedIndex(s32 mode) {
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, mode & 0xFF, 0x3C0, 0),
              0);
  appendRenderPrim(1, 0x0c);
}