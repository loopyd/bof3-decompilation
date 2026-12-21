#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, already bound by this target's map row
 * g_battle_work = 0x1F800044. Each read re-materialises the cell address with
 * its own lui/lw pair, which is what the original emits before the gate test
 * and after the loader call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in the main executable, outside this
 * overlay's image; the sibling lift stateIncrementStepIndex guards on the same
 * record's byte 0xB with the same unsigned bound. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Resolved battler form code in the main executable, outside this overlay's
 * image: it scales by eight bytes into the per-form pointer tables below. */
extern u8 dragonFormCode; /* @source 0x801463C9 @kind unknown */

/* EMI stream hint byte in the main executable, outside this overlay's image;
 * the shared lifts decrementHintHintFamily and requestStreamSlotProgress name
 * the same cell so. Below it indexes the halfword slot ids of the selected
 * form row. */
extern u8 D_80145024; /* @source 0x80145024 @kind unknown */

/* The two per-form pointer tables of the main executable, outside this
 * overlay's image, both indexed by the form code scaled by eight bytes. The
 * original loads each word with symbol-plus-offset addressing
 * (`lui $at,%hi(SYM)` + `addu at,at,index` + `lw %lo(SYM)(at)`), so both keep a
 * flat symbol instead of one shared record type. */
extern u32 D_800B499C[]; /* @source 0x800B499C @kind table */
extern u32 D_800B49A0[]; /* @source 0x800B49A0 @kind table */

/* EMI loader slot opener of the main executable, outside this overlay's image;
 * the shared lifts decrementHintHintFamily and stateReadinessCountdownAdvance
 * call the same address with a slot id. */
void func_80161FDC(u32 slot_id);

/* @source 0x801EF070
 * @behavior Entry 2 of the five-entry work-byte-3 handler table at 0x801EEC10
 *           (0x801EEEA8, 0x801EEF24, 0x801EF070, 0x801EF138, 0x801EF2A0) that
 *           dispatchWorkPhase copies into its frame and indexes with the work
 *           object's byte 3. It reads the scratchpad work-object pointer cell
 *           at 0x1F800044 once, before its 0x18-byte frame is created, and
 *           compares the work object's byte 0xB against 1; every other value
 *           returns immediately. On that match it reads the shared battle work
 *           record 0x801EB4E0 and tests its byte 8 with an unsigned bound of
 *           two. Below two it selects the pointer table at 0x800B499C, at two
 *           and above the one at 0x800B49A0; in either arm the form code at
 *           0x801463C9 selects the row at an eight-byte stride and the EMI
 *           stream hint byte 0x80145024 indexes the halfword entry of that
 *           row. The loaded halfword is opened as an EMI stream slot through
 *           func_80161FDC, and the body then re-reads the scratchpad cell and
 *           increments the work object's byte 3, advancing the handler index.
 *           The frame 0x18 keeps $ra at 0x10 across the call; it takes no
 *           arguments, returns nothing and reads or writes no other state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void openFormHintSlot(void) {
  if (g_battle_work[0xB] == 1) {
    if (battleCurrentLocalWork[8] < 2u) {
      func_80161FDC(((u16 *)D_800B499C[dragonFormCode * 2])[D_80145024]);
    } else {
      func_80161FDC(((u16 *)D_800B49A0[dragonFormCode * 2])[D_80145024]);
    }
    g_battle_work[3]++;
  }
}
