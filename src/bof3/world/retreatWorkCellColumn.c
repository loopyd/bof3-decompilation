#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell holding the two row-code words. The
 * original reloads the cell for each access group. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind bss */

/* Shared three-argument overlay helper of the main executable, declared wide
 * here because the original passes the untruncated cell coordinates. */
/* @source 0x80155038 */
extern void func_80155038(s32 x, s32 y, u32 size);

/* Shared cue queue of the main executable. */
/* @source 0x801A4BC0 */
extern void func_801A4BC0(s32 x, s32 y, u32 size);

/* @source 0x801F3BA0
 * @behavior Retreats the two-row work-cell window by one column. It takes the
 *           two projected position words, derives the cell column from the
 *           first by an arithmetic shift right by sixteen and one step up, and
 *           the row from the second by the same arithmetic shift; it runs
 *           func_80155038 with size 0 at that cell and queues a shared cue
 *           through func_801A4BC0 with the byte at work offset +0x19, then
 *           steps the row up by 1, runs the same size-0 helper and queues the
 *           byte at work offset +0x1D. Finally it shifts both work row-code
 *           words at +0x18 and +0x1C left by eight, which drops the right
 *           column byte of each word and moves the left column byte into the
 *           right slot. Takes two position word arguments, returns nothing and
 *           keeps a 0x20-byte frame saving $ra, $s0 and $s1. The span
 *           0x801F3BA0-0x801F3C4B is one complete function of 0xAC bytes with
 *           its own prologue and one jr ra epilogue, so it is neither data nor
 *           a fragment; an exact scan of all 398 payloads under out/binaries
 *           found only its own bytes and a masked-jal scan found no
 *           relocation-different twin, so clone is ineligible. The exact
 *           neighbour lifts stateModeWorkPosition and stateWorkPositionAdvance
 *           supply its two signed position-word arguments, and the exact
 *           neighbour lift probeLeftColumnCodes supplied the cell-cue call
 *           spelling of this map-cell family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void retreatWorkCellColumn(s32 arg0, s32 arg1) {
  s32 x;
  s32 y;

  x = (arg0 >> 16) + 1;
  y = arg1 >> 16;
  func_80155038(x, y, 0);
  func_801A4BC0(x, y, D_1F800044[0x19]);
  func_80155038(x, y + 1, 0);
  func_801A4BC0(x, y + 1, D_1F800044[0x1D]);
  FIELD_REF(u32, D_1F800044, 0x18) <<= 8;
  FIELD_REF(u32, D_1F800044, 0x1C) <<= 8;
}
