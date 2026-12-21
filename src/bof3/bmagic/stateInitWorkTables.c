#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell after each store group
 * that writes through the loaded pointer because a store through the loaded
 * pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer cell at 0x801EB4E0 in main RAM, outside
 * this overlay image and bound by the generated undefined-syms map. The body
 * copies its byte 0x08 and its word triplet 0x34, 0x38 and 0x3C into the work
 * object. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-RAM flag byte raised to 1 after the halfword span rewrite. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared main-executable helper invoked with selector 0x100. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEDA0
 * @behavior Initial handler of the seven-word work handler run at
 *           0x801EEC04..0x801EEC1C, selected while the scratchpad work
 *           object's byte 1 is zero by the overlay dispatcher at 0x801EEC44,
 *           so no jal word in the payload names this span. It first rewrites
 *           two shared main-RAM halfword spans in one pointer loop of 0x100
 *           entries: each halfword of 0x80033C00 is copied into 0x80037C00
 *           with bit 0x8000 set, and each halfword of 0x80036C00 is copied
 *           unchanged into 0x8003AC00. It then raises the shared flag byte at
 *           0x80145988 to 1 and calls requestResourceSelector with selector 0x100. Next
 *           it copies byte 0x08 of the shared battle work record reached
 *           through 0x801EB4E0 into work byte 0x08, copies record words 0x34,
 *           0x38 and 0x3C into the same work words, clears work byte 0xA
 *           between the word 0x3C load and its store, and advances work byte
 *           0x01 by one so the dispatcher moves to the next handler. Takes no
 *           arguments and returns nothing; the 0x18-byte frame keeps only $ra
 *           at 0x10 across the one call. The roles of the two halfword spans,
 *           of flag byte 0x80145988 and of selector 0x100 are not established
 *           here, so they stay offset- or address-anchored. Statement order,
 *           operand forms and declaration style follow the exact siblings
 *           stateInitWorkSlots, stateSeedWorkSlots and stateResetPoolTables,
 *           which carry the same record copy, the same span rewrite and the
 *           same flag-plus-helper tail. No byte-identical copy of this
 *           0xE4-byte span exists in any payload under out/binaries.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitWorkTables(void) {
  u32 *record;
  u32 *work;
  u16 *source;
  u16 *target;
  u16 *source2;
  u16 *target2;
  u32 count;

  count = 0;
  target2 = (u16 *)0x8003AC00;
  source2 = (u16 *)0x80036C00;
  target = (u16 *)0x80037C00;
  source = (u16 *)0x80033C00;
  for (; count < 0x100; count++) {
    target[count] = source[count] | 0x8000;
    target2[count] = source2[count];
  }
  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
  g_battle_work[8] = battleCurrentLocalWork[8];
  work = (u32 *)g_battle_work;
  record = (u32 *)battleCurrentLocalWork;
  work[0xD] = record[0xD];
  work[0xE] = record[0xE];
  work[0xF] = record[0xF];
  ((u8 *)work)[0xA] = 0;
  g_battle_work[1]++;
}
