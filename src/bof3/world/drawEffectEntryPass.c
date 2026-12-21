#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Effect entry draw pass at this target's 0x801F5580: stamps the shared
 * primitive cursor and draws one 0x2C-byte effect entry handed in $a0. */
void renderRotatedOffsetsBlue(u8* entry);

/* Shared projection setup at 0x801AFE18: fills the 0x20-byte projection
 * scratch this pass owns on its own frame. */
void func_801AFE18(void* arg0);

/* @source 0x801F5940
 * @behavior Overlay effect entry draw pass over the sixteen 0x2C-byte-stride
 *           entries of the shared effect table at 0x800E48C0. It installs
 *           GetTPage(0, 1, 0x380, 0x100) on the packet published at
 *           g_PrimCursor through SetDrawMode with dfe 0 and dtd 1, appends the
 *           0xC-byte draw-mode packet under ordering-table slot 2, runs the
 *           0x20-byte projection setup 0x801AFE18 on its own stack scratch,
 *           and then walks the sixteen entries: it draws each entry through
 *           0x801F5580, adds 0x10 to that entry's spin halfword at +0x24 and
 *           advances to the next entry. It takes no arguments and returns
 *           nothing.
 *
 *           Naming evidence: the target's own splat annotations on the caller
 *           rows call 0x801F5940 the 0x800E48C0 draw pass, and the table it
 *           walks is the 0x2C-byte-stride effect table the same annotations
 *           name at that base.
 *
 *           Shape evidence: the lifted sibling drawEffectEntriesAdvance in
 *           emi/world04/area188/13 at 0x801F44B4 carries this same 0xB4-byte
 *           body, and the two differ in one word only, the jal at offset 0x6C
 *           that calls their own overlay's renderRotatedOffsetsBlue copy; a
 *           relocated sibling is shape evidence and not clone eligibility, so
 *           this body was seeded in the sibling's spelling with this target's
 *           own callee. The span opens with a frame-creating prologue and
 *           closes with jr ra, and analysis data-candidates on this target
 *           lists only 0x801F5F58, so the data lever is declined. Its row
 *           starts at its own glabel and ends where the next declared boundary
 *           begins, so the carve lever is declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawEffectEntryPass(void) {
  u8 scratch[0x20];
  u8* entry;
  u8 index;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x380, 0x100), 0);
  GpuAppendPrim(2u, 0x0Cu);
  func_801AFE18(scratch);

  entry = PSX_PTR(u8, 0x800E48C0u);
  index = 0u;

  do {
    renderRotatedOffsetsBlue(entry);
    FIELD_REF(u16, entry, 0x24u) = (u16)(FIELD_REF(u16, entry, 0x24u) + 0x10);
    entry += 0x2Cu;
    index += 1u;
  } while (index < 0x10u);
}
