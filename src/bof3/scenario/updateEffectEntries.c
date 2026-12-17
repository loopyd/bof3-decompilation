#include "bof3/bof3.h"
#include "gpu/prim.h"

s32 renderEffectEntryQuad(u8* record);
void renderEffectEntryFan(u8* record);
void func_801AFE18(void* arg0);

/* @source 0x801F9EFC
 * @behavior Per-frame pass over the 0x40 0x20-byte-stride effect entries at
 * 0x800E515C. It first arms the sprite draw mode with GetTPage(0, 1, 0x3C0,
 * 0), SetDrawMode at g_PrimCursor and the 0x0C-byte mode packet, then fills the
 * 0x20-byte projection scratch through func_801AFE18. It sweeps the table with
 * an unsigned byte counter and, for each entry whose lead byte reads non-zero,
 * calls renderEffectEntryQuad and, when that returns a non-zero low byte, renderEffectEntryFan.
 * It then decrements the entry countdown byte at offset 2, adds 0x2000 to the
 * entry word at 0x14, adds 0x100000 plus the updated word at 0x18 into the entry
 * word at 0x0C, and clears the lead byte when the countdown reaches zero; it
 * returns 1 once any entry was live and 0 otherwise. Its 0x50-byte frame holds
 * the 0x20-byte projection scratch, the outgoing fifth argument slot of
 * SetDrawMode, the saved $ra and $s0-$s3.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 updateEffectEntries(void) {
  u8 scratch[0x20];
  u8* entry;
  u8* fields;
  u8 index;
  u8 countdown;
  u16 tpage;
  s32 active;
  s32 delta;

  active = 0;
  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  entry = PSX_PTR(u8, 0x800E515Cu);
  index = 0;
  GpuAppendPrim(1, 0xC);
  func_801AFE18(scratch);
  do {
    if (*entry != 0) {
      if ((renderEffectEntryQuad(entry) & 0xFF) != 0) {
        renderEffectEntryFan(entry);
      }
      fields = entry + 2;
      *(s32*)(fields + 0x12) += 0x2000;
      delta = *(s32*)(fields + 0x16) + 0x100000;
      *(s32*)(fields + 0x16) = delta;
      *(s32*)(fields + 0x0A) += delta;
      countdown = (u8)(fields[0] - 1);
      fields[0] = countdown;
      if (countdown == 0) {
        *entry = 0;
      }
      active = 1;
    }
    entry += 0x20;
    index++;
  } while (index < 0x40);
  return active;
}
