#include "bof3/bof3.h"

/* Experience-table sum of this overlay, defined by sumLevelExp.c: the character
 * row and the number of leading level entries it adds. */
extern s32 sumLevelExp(u8 row, u8 count);

/* @source 0x801D504C
 * @behavior Computes the experience progress of one character within its
 *           current level for the shared BATE status panels: it sums the
 *           experience thresholds below level and level+1 with sumLevelExp(row,
 *           level) and sumLevelExp(row, (u8)(level + 1)); when the two sums are
 *           equal it returns 0, and otherwise it scales the current exp past
 *           the lower sum by 24 across the span between the two sums
 *           ((exp - base) * 24 / (next - base)) and returns the low byte of
 *           that quotient. A payload cmp of the two 0x9C-byte spans at
 *           0x801D504C here and 0x801D5FF4 in emi/etc/shisu/00 shows the two
 *           bodies are byte-identical except the two sumLevelExp jump words and
 *           the internal jump word, each shifted by the 0xFA8 offset delta
 *           between the spans.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 computeLevelExpProgress(u8 row, u8 level, u32 exp) {
  s32 base;
  s32 next;

  base = sumLevelExp(row, level);
  next = sumLevelExp(row, (u8)(level + 1));
  if (next != base) {
    return (u8)(((exp - base) * 24) / (next - base));
  }
  return 0;
}
