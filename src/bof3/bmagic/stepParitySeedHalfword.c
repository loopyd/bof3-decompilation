#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u16 D_801492D8; /* @source 0x801492D8 @kind unknown */

/* @source 0x801EF540
 * @behavior Per-frame work handler of this overlay, entry three of the six-word
 *           handler table at 0x801F0C40 that callWorkStepTable indexes with
 *           work byte 1, so the payload holds no jal to it. It reads the work
 *           object through the scratchpad pointer cell at 0x1F800044, tests bit
 *           0 of work byte 9 (lbu / andi 0x1 / beqz) and steps the shared
 *           halfword at 0x801492D8 by 20 in the selected direction, up (+0x14)
 *           when the bit is set and down (-0x14) when it is clear. Each arm
 *           takes its own pointer to the halfword, so both arms materialise the
 *           address with lui / addiu and read it at displacement 0, and the one
 *           store of the join writes through that same base. It then re-reads
 *           the cell and decrements work byte 9 in place (lbu / addiu -1 / sb /
 *           andi 0xFF / bnez), returning while that countdown is still nonzero.
 *           On zero it re-reads the cell, seeds the halfword at 0x801492D8 with
 *           -682, sets work byte 9 to 60, re-reads the cell and advances work
 *           byte 2 by one, which moves the dispatcher to the next work-byte-2
 *           step. The signed store of -682 reaches the bnez delay slot as one
 *           li and re-materialises $at for the store; the byte-9 seed is
 *           materialised after that store, and each store group re-materialises
 *           the cell. Leaf with no frame; takes no arguments, returns nothing
 *           and reads or writes no other state. Its 176 bytes compare equal to
 *           0x801EF274..0x801EF323 of emi/bmagic/magic222/03 (the exact sibling
 *           stepLowBitSeed) except the byte-9 seed immediate (60 here, 22
 *           there) and the two low bytes of its own absolute jump word, so the
 *           statement order and operand forms are taken from that sibling and
 *           this span's own constants from its bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepParitySeedHalfword(void) {
  u16 *half;
  u16 value;

  if (g_battle_work[9] & 1) {
    half = &D_801492D8;
    value = *half + 0x14;
  } else {
    half = &D_801492D8;
    value = *half - 0x14;
  }
  *half = value;
  if (--g_battle_work[9] == 0) {
    *(s16 *)&D_801492D8 = -0x2AA;
    g_battle_work[9] = 0x3C;
    g_battle_work[2]++;
  }
}
