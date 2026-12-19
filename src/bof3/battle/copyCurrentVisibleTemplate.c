#include "bof3/battle/battle03_internal.h"

/* @behavior copies the current local battler's visible values and masked flags into
 * the template record selected by byte `0x13c`.
 * @source 0x801DD8AC
 * @status exact
 * @match 100.00
 * @residual none
 */
/* The volatile views on partyStatusFlagsTable..partySpillThresholdTable/inputRecordFlagTable..characterThresholdTable pin the
 * original per-field load->store interleave; without them gcc hoists all loads
 * above the stores (asm-diff proven). characterIndexTable stays non-volatile: a volatile
 * selector read emits a redundant andi 0xff after the lbu.
 */
void copyCurrentVisibleTemplate(u32 arg0) {
  u32 local_offset;
  u32 template_offset;
  u16 flags;

  arg0 &= 0xffu;
  local_offset = ((arg0 << 2) + arg0) << 6;
  if ((((u8*)partyWorkRecordTable)[local_offset] & 1u) != 0u) {
    template_offset = characterIndexTable[local_offset] * 0xa4u;
    *(volatile u16*)&characterRecordHpTable[template_offset] = *(volatile u16*)&partyCurrentHpTable[local_offset];
    *(volatile u16*)&characterAbilityLevelTable[template_offset] = *(volatile u16*)&partyLearnedLevelTable[local_offset];
    characterThresholdTable[template_offset] = partySpillThresholdTable[local_offset];
    flags = *(volatile u16*)&partyStatusFlagsTable[local_offset] & 0x60a0u;
    *(volatile u16*)&partyStatusFlagsTable[local_offset] = flags;
    *(volatile u16*)&inputRecordFlagTable[template_offset] = flags;
  }
}
