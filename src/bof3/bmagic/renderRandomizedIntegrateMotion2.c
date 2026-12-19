#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 @kind function */
extern void renderArgumentGreyCentre(s32 scale); /* @source 0x801F0910 @kind function */
extern void renderWorkObjectMatrix(void); /* @source 0x801EF414 @kind function */
extern void renderFansOppositeDepths(void); /* @source 0x801F026C @kind function */

/* @source 0x801EFD80
 * @behavior Handler at entry 2, zero-based, of the five-entry code pointer
 *           table based at 0x801F0C24 that the dispatcher at 0x801EFBBC
 *           indexes. Calls the shared helper at 0x800AF764, draws through
 *           0x801F0910 with a random scale from 24 to 27, installs the work
 *           transform through 0x801EF414, invokes 0x801F026C and pops the
 *           matrix. On odd frames increments work byte 9. Decrements work byte
 *           0xA, adds word 0x20 into word 0x14, and accumulates the resulting
 *           word into halfword 0x3E. At countdown zero, resets word 0x14 to
 *           -16, byte 0xA to 8 and word 0x20 to 4, then increments work byte 2
 *           through a reloaded scratchpad pointer. Takes no arguments and
 *           returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRandomizedIntegrateMotion(void) {
  u8 *work;
  u8 count;
  u8 *reset;
  u8 *step;

  updateBattleWorkPass();
  renderArgumentGreyCentre((rand() & 3) | 24);
  renderWorkObjectMatrix();
  renderFansOppositeDepths();
  PopMatrix();
  if (D_80143E6C & 1) {
    g_battle_work[9]++;
  }
  work = g_battle_work;
  count = (u8)(work[0xA] - 1);
  *(s32 *)(work + 0x14) += *(s32 *)(work + 0x20);
  *(u16 *)(work + 0x3E) += *(s32 *)(work + 0x14);
  work[0xA] = count;
  if (count == 0) {
    reset = g_battle_work;
    *(s32 *)(reset + 0x14) = -16;
    reset[0xA] = 8;
    step = g_battle_work;
    *(s32 *)(reset + 0x20) = 4;
    step[2]++;
  }
}
