#include "bof3/bof3.h"

/* Owner-record helpers of the shared main executable this archive family's
 * battle setup hooks call: 0x800AC844 clears bit 0x40 in the leading byte of the
 * record selected by the owner id, and 0x800AC870 starts the record band its
 * second argument points at for that owner with that mode. */
void func_800AC844(u8 id);                     /* @source 0x800AC844 */
void func_800AC870(u8 id, u8* band, s32 mode); /* @source 0x800AC870 */

/* Presence halfword of the enemy work segment: 0x801EB6B2, 0x82 bytes into the
 * band at 0x801EB630, and its 0x4000 bit decides whether this hook starts that
 * band. The other two bands this hook starts sit 0x96 and 0x1AE bytes above the
 * halfword, the three of them one 0x118-byte record stride apart. */
extern u8 enemyStatusFlagTable[]; /* @source 0x801EB6B2 @kind unknown */

/* @source 0x800C292C
 * @behavior Battle setup hook of this overlay, the second member of the
 *           handler trio the installer publishBattleHooks21 (0x800C26DC)
 *           publishes into the shared battle hook slot 0x801463A8; no jal in
 *           this payload reaches it and the installer's lui/addiu pair with
 *           its store is the only word naming it. It loads one local pointer to
 *           the enemy work segment halfword 0x801EB6B2 and tests that
 *           halfword's 0x4000 bit: while the bit is clear it starts the band
 *           at 0x801EB630 for owner 2 through func_800AC870 with mode 1 and
 *           settles that owner record with func_800AC844(2). On every path it
 *           then starts the band at 0x801EB748 for owner 3 and the band at
 *           0x801EB860 for owner 4, both with mode 0, settling each owner
 *           record with func_800AC844 under the same id right after its band
 *           start. Only the band addresses are taken from the one pointer, so
 *           the three are written as constant displacements from it; the
 *           0x18-byte frame keeps $ra at 0x14 and the one saved register $s0
 *           at 0x10. Takes no arguments and returns nothing. Same body as the
 *           sibling setup hooks setupOwner0Bands (0x800C2378) and
 *           setupOwner1Bands (0x800C265C) of this overlay, which pass owner 0
 *           and owner 1 instead of owner 2 to their two gated helpers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupOwner2Bands(void) {
  u8* band;

  band = enemyStatusFlagTable;
  if ((*(u16*)band & 0x4000) == 0) {
    func_800AC870(2, band - 0x82, 1);
    func_800AC844(2);
  }
  func_800AC870(3, band + 0x96, 0);
  func_800AC844(3);
  func_800AC870(4, band + 0x1AE, 0);
  func_800AC844(4);
}
