#include "bof3/bof3.h"

/* The engine helpers this arming binds to: 0x8017A620 is the PsyQ GetTPage,
 * which returns the u_short texture page word for the given clut, priority
 * and page coordinates, 0x8017C2D8 is the PsyQ SetDrawMode, which seeds the
 * draw-mode fields of a primitive, and 0x8014E5A0 appends a primitive of the
 * given class and size to the ordering table. */
extern void appendRenderPrim(u8 ot_index, u8 primitive_size);

/* The shared primitive cursor the engine publishes for the overlay emitters. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* @source 0x801F3838
 * @behavior Arms the overlay texture-page draw mode for one draw priority
 *           and appends the 0xC-byte draw-mode packet. It masks the
 *           priority to its low byte, computes the page word with
 *           GetTPage(0, mode & 0xFF, 0x380, 0x100), seeds the shared
 *           primitive cursor g_PrimCursor through SetDrawMode with dfe 0,
 *           dtd 0, the low 16 bits of that page word as the tpage and a
 *           null tw, then appends the packet through appendRenderPrim with
 *           class 2 and size 0xC. renderGlyphGridMarkers arms it with
 *           priorities 2 and 1 around its glyph-grid pass and
 *           renderGlyphBannerSelection with priority 0. Takes the priority
 *           by value and returns nothing; keeps a 0x20-byte frame holding
 *           only the return address at 0x18.
 * @status exact
 * @match 100.00
 * @residual none
 */
void forwardMaskedIndex(s32 mode) {
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetTPage(0, mode & 0xFF, 0x380, 0x100), 0);
  appendRenderPrim(2, 0xC);
}