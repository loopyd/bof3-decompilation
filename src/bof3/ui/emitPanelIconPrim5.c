#include "bof3/bof3.h"
#include "ui/panel_task.h"

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* @source 0x801D9AC8
 * @behavior Emits one 8-byte panel icon sprite packet at g_PrimCursor:
 *           SetSprt8 initialises the packet, the two signed coordinates fill
 *           the halfwords at 0x8 and 0xA, the two 32-bit arguments fill the
 *           bytes at 0xC and 0xD after a left shift of three, the fifth
 *           argument read from the caller frame as an unsigned halfword fills
 *           0xE and the sixth, read as an unsigned byte, fills 0x04, 0x05 and
 *           0x06. It marks the packet semi transparent with a zero argument and
 *           appends it through appendRenderPrim(1, 0x10) before returning. Its
 *           0x30-byte frame only keeps $s0 to $s6 and $ra across that work.
 *           The 0xB8 bytes equal emitPanelIconPrim at 0x801D2520 in
 *           emi/etc/sisyou/00, 0x801D5620 in emi/etc/shisu/00, 0x801D4678 in
 *           emi/etc/bate/00 and 0x801DA120 in emi/etc/shop/00, so the body is
 *           the shared PANEL_ICON_PRIM template with no target-specific
 *           literal.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitPanelIconPrim(s16 arg0, s16 arg1, s32 arg2, s32 arg3, u16 arg4,
                       u8 arg5) {
  IconPrim *icon;

  icon = (IconPrim *)g_PrimCursor;
  SetSprt8((SPRT_8 *)icon);
  icon->unk_08 = arg0;
  icon->unk_0A = arg1;
  icon->unk_0C = (s8)(arg2 * 8);
  icon->unk_0D = (s8)(arg3 * 8);
  icon->unk_0E = arg4;
  icon->unk_06 = arg5;
  icon->unk_05 = arg5;
  icon->unk_04 = arg5;
  SetSemiTrans(icon, 0);
  appendRenderPrim(1, 0x10);
}
