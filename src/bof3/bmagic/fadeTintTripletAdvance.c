#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every store
 * group because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image and
 * already bound by this target's generated undefined_syms_auto.txt. Only its
 * byte 0xB, the shared record's own countdown, is decremented here. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-executable helper that releases the queued slot state. It is
 * reached from the saturation arm only and carries no arguments. */
extern void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* @source 0x801EF4F0
 * @behavior Per-frame tint-fade step of this overlay. It reads the scratchpad
 *           work object through the pointer cell at 0x1F800044 and subtracts
 *           0x10 from each of the three tint-channel bytes 0x5D, 0x5E and 0x5F
 *           with byte-width read-modify-writes (lbu / addiu -0x10 / sb), then
 *           re-reads the cell and advances the work word at 0x40 by 0x1800 with
 *           a word-width read-modify-write (lw / addiu 0x1800 / sw). The same
 *           pointer that carries the word 0x40 also supplies the signed byte
 *           0x5D, which the original compares against -0x80 with a signed load
 *           (lb / addiu $v0,$zero,-0x80 / bne). Only when that signed channel
 *           reaches its minimum does the body re-read the shared record pointer
 *           at 0x801EB4E0, decrement its byte 0xB and call the shared helper
 *           clearQueuedSlotState; the decrement store fills the call's delay
 *           slot. Takes no arguments, returns nothing and reads or writes no
 *           other state. The statement order, the u8 decrement view and the
 *           (s8 *) saturation test follow the exact sibling
 *           decrementNonzeroSubtractChannel, which decrements the same three
 *           channels by 8 and guards the same arm with the same signed compare.
 * @status exact
 * @match 100.00
 * @residual none
 */
void fadeTintTripletAdvance(void) {
  u8 *work;

  work = g_battle_work;
  work[0x5D] -= 0x10;
  g_battle_work[0x5E] -= 0x10;
  g_battle_work[0x5F] -= 0x10;
  work = g_battle_work;
  *(s32 *)(work + 0x40) += 0x1800;
  if (((s8 *)work)[0x5D] == -0x80) {
    battleCurrentLocalWork[0xB]--;
    clearQueuedSlotState();
  }
}
