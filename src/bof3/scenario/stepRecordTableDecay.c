#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 @kind function */
extern void func_801AFE18(void* arg0); /* @source 0x801AFE18 @kind function */
extern void renderRedCenteredHeight(u8* record); /* @source 0x801D2424 @kind function */

/* @source 0x801D2634
 * @behavior Per-frame step of the 16-entry six-byte-stride record table at
 * 0x800E60A0. It first arms the sprite draw mode for the table -
 * GetTPage(0, 1, 0x380, 0x100) yields the texture page, that page is handed to
 * SetDrawMode together with the primitive published at g_PrimCursor, and the
 * 0x0C-byte draw-mode packet is queued at 0x8014E5A0 with slot 7 - then fills
 * the 0x20-byte projection scratch at $sp+0x18 through 0x801AFE18 and walks
 * the 16 entries with an unsigned byte counter, stepping the entry base
 * pointer by six. For every entry whose claim byte at +0x0 reads non-zero it
 * advances that entry state byte at +0x2: on state 0 it claims the entry,
 * writing 4 to the entry bytes at +0x1 and +0x3, the signed halfword argument
 * to +0x4 and one more than the state byte back to state; on state 1 it
 * increments the state byte; on state 2 it subtracts 8 from the halfword at
 * +0x4 and clears the claim byte once that halfword reads negative. After the
 * switch it draws every entry whose state byte is still non-zero through
 * 0x801D2424 with the entry base in $a0. It returns non-zero when at least
 * one entry claim byte read non-zero; its 0x58-byte frame holds the
 * projection scratch at $sp+0x18, the outgoing draw-mode argument at
 * $sp+0x10 and saves $ra and $s0-$s5.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepRecordTableDecay(s32 entry_value) {
  u8 scratch[0x20];
  u8* record;
  u8 index;
  u16 tpage;
  u8 active;

  active = 0;
  tpage = GetTPage(0, 1, 0x380, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  record = PSX_PTR(u8, 0x800E60A0u);
  index = 0;
  appendRenderPrim(7, 0xC);
  func_801AFE18(scratch);
  do {
    if (FIELD_REF(u8, record, 0x0) != 0) {
      active = 1;
      switch (FIELD_REF(u8, record, 0x2)) {
        case 0:
          FIELD_REF(u8, record, 0x1) = 4;
          FIELD_REF(u8, record, 0x3) = 4;
          FIELD_REF(s16, record, 0x4) = entry_value;
          FIELD_REF(u8, record, 0x2) += 1;
          break;
        case 1:
          FIELD_REF(u8, record, 0x2) += 1;
          break;
        case 2:
          FIELD_REF(s16, record, 0x4) -= 8;
          if (FIELD_REF(s16, record, 0x4) < 0) {
            FIELD_REF(u8, record, 0x0) = 0;
          }
          break;
      }
      if (FIELD_REF(u8, record, 0x2) != 0) {
        renderRedCenteredHeight(record);
      }
    }
    record += 0x6;
    index += 1;
  } while (index < 0x10);

  return active;
}
