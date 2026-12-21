#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */
extern u8 D_801F59E8;
extern u8 D_801F59EC;
extern u8 tableColourRamp[]; /* @source 0x801F511C @kind data */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind unknown */

void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 */

/* @source 0x801F2EA0
 * @behavior Entry 1 of the second byte-1 dispatch table of this overlay
 *           (0x801F5130, indexed by the dispatcher at 0x801F2E20), after the
 *           entry-0 seed stateSeedColourRamp at 0x801F2E64 that writes 0xF into
 *           the colour byte 0x801F59EC, zero into the phase byte 0x801F59E8
 *           and zero into work record byte 9. It post-increments the work
 *           record byte at offset 0x09 and, once the pre-increment value has
 *           reached 0x10, loads the byte at ramp table 0x801F511C indexed by
 *           the phase byte 0x801F59E8 into 0x801F59EC, clears work record byte
 *           0x09 and advances the phase byte modulo 8 by post-incrementing it
 *           and clearing it once the pre-increment value has reached 7. Every
 *           call then opens the shared primitive cursor g_PrimCursor as a
 *           semi-transparent POLY_G4 pass: SetDrawMode with dfe 0, dtd 1 and
 *           the texture page GetTPage(2, 2, 0x140, 0x140), a 0xC-byte
 *           draw-mode packet appended at ordering index 6 through 0x8014E5A0,
 *           SetPolyG4 on the cursor, the colour byte 0x801F59EC written into
 *           the red and blue bytes of all four vertices with green cleared, and
 *           the quad spanning (0, 0) to (0x140, 0x140); SetSemiTrans on the
 *           cursor and 0x8014E5A0(2, 0x24) close the pass. Takes no arguments
 *           and returns nothing; the 0x20-byte frame keeps $ra at 0x1C and $s0
 *           at 0x18 across the calls, and the four colour pairs reload the
 *           colour byte because the cursor stores may alias it.
 *
 *           Shape evidence: the entry body matches the exact sibling
 *           toggleShadeExpiryShade at 0x801F2F6C in world04/area188/13, whose
 *           work byte 9 post-increment, table-indexed colour reload, clearing
 *           of byte 9 and selector advance measured exact with the same
 *           GetTPage/SetDrawMode/GpuAppendPrim/SetPolyG4 sequence; this span
 *           instead indexes its own ramp table 0x801F511C with the phase byte
 *           0x801F59E8 and advances it modulo 8, and colours red and blue from
 *           that byte where the sibling colours red alone, so the siblings are
 *           shape evidence and not clone sources.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateDrawColourRamp(void) {
  POLY_G4* quad;

  if (scratchpadWorkPointer[9]++ >= 0x10) {
    D_801F59EC = tableColourRamp[D_801F59E8];
    scratchpadWorkPointer[9] = 0;
    if (D_801F59E8++ >= 7) {
      D_801F59E8 = 0;
    }
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(2, 2, 0x140, 0x140), 0);
  appendRenderPrim(6, 0xC);
  quad = (POLY_G4*)g_PrimCursor;
  SetPolyG4(quad);
  quad->r0 = quad->r1 = D_801F59EC;
  quad->g0 = quad->g1 = 0;
  quad->b0 = quad->b1 = D_801F59EC;
  quad->r2 = quad->r3 = D_801F59EC;
  quad->g2 = quad->g3 = 0;
  quad->b2 = quad->b3 = D_801F59EC;
  quad->x0 = 0;
  quad->y0 = 0;
  quad->x1 = 0x140;
  quad->y1 = 0;
  quad->x2 = 0;
  quad->y2 = 0x140;
  quad->x3 = 0x140;
  quad->y3 = 0x140;
  SetSemiTrans((POLY_G4*)g_PrimCursor, 1);
  appendRenderPrim(2, 0x24);
}
