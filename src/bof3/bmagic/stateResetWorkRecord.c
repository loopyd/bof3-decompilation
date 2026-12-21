#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original reads it once for the countdown and
 * re-reads it after the copy-group store for each later field store. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer cell in main RAM at 0x801EB4E0, outside
 * this overlay image and already bound by the generated undefined-syms map. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* @source 0x801EEEE4
 * @behavior Per-frame work handler selected by the handler table at
 *           0x801EF770 through work-object byte 1. It reads the work-object
 *           pointer cell at 0x1F800044 once and decrements the object's
 *           unsigned byte 9 at byte width, testing the truncated stored value
 *           without a second cell read. Only when that countdown reaches zero
 *           does it re-read the shared record pointer at 0x801EB4E0 and the
 *           work pointer cell, copy record words 0x34, 0x38 and 0x3C into the
 *           work object, set the tint channel byte 0x5D to 0x10 and the work
 *           bytes 9 and 0xA to 0x10 and 4 through their own cell reads, then
 *           advance work byte 2 by one. Takes no arguments, returns nothing
 *           and touches no other state; the leaf has no frame or calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetWorkRecord(void) {
  if (--g_battle_work[9] == 0) {
    u32 *record = (u32 *)battleCurrentLocalWork;
    u32 *work = (u32 *)g_battle_work;

    work[0xD] = record[0xD];
    work[0xE] = record[0xE];
    work[0xF] = record[0xF];
    ((u8 *)work)[0x5D] = 0x10;
    g_battle_work[9] = 0x10;
    g_battle_work[0xA] = 4;
    g_battle_work[2]++;
  }
}
