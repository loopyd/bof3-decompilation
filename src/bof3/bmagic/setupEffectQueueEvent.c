#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, already bound by this target's map row
 * g_battle_work = 0x1F800044. Each access re-materialises the cell address
 * with its own lui/lw pair, which is what the original emits before every
 * load of the cell and before the two arm stores of the double-store test. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Resolved battler form code in the main executable, outside this overlay's
 * image. func_800A68A4 publishes it at 0x801463C9; the shared battle lifts
 * name the same cell. The original reads it once before the effect lookup and
 * again after the event queue call, so the address stays in a register and
 * both uses are fresh loads. */
extern u8 dragonFormCode; /* @source 0x801463C9 @kind unknown */

/* Shared battle effect mode byte in the main executable, outside this
 * overlay's image. The original stores the constant 1 here before the effect
 * lookup. */
extern u8 battleEffectModeState; /* @source 0x801483C3 @kind data */

/* Per-form object-id table in the main executable, outside this overlay's
 * image: one unsigned byte per form code, consumed by the texture-handle
 * lookup at 0x801502D0. */
extern u8 D_800B4C90[]; /* @source 0x800B4C90 @kind table */

/* Shared eight-byte effect descriptor slot in the main executable, outside
 * this overlay's image: the copied descriptor resolveTextHandle answers for and
 * the queued event row points at. */
extern u8 D_80149298[]; /* @source 0x80149298 @kind data */

/* Shared battle target byte in the main executable, outside this overlay's
 * image: it indexes the 0x140-byte-stride local work-record array below
 * exactly as the other battle lifts use it. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Class byte +0x79 of the 0x140-byte local work records based at 0x80145E90,
 * in the main executable outside this overlay's image. The original reaches
 * it with its own displacement (lui $at,%hi / addu $at,$at,index*0x140 / lbu
 * %lo), so it keeps a flat symbol instead of a record pointer. */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 @kind data */

/* Shared main-executable services, each outside this payload and each bound by
 * a declaration Splat already resolves: 0x800A68A4 resets the acting battler's
 * party record state and installs the form the tables below are indexed by,
 * 0x801502D0 resolves a cue texture handle, 0x801501E4 is the bounded copy and
 * 0x801DE560 queues one battle event row. */
void func_800A68A4(void);
u32 resolveTextHandle(u32 arg0); /* @source 0x801502D0 */
void copyBoundedString(void *destination, void *source, u32 count); /* @source 0x801501E4 */
void func_801DE560(u8 arg0, u8 arg1, u8 arg2, u8 arg3, u32 arg4);

/* @source 0x801EECB0
 * @behavior Entry 0 of the three-entry code pointer table at 0x801EEC04
 *           (0x801EECB0, 0x801EEDE0, 0x801EF938) that dispatchWorkStep copies
 *           into its frame and indexes with the work object's byte 1, so this
 *           span seeds the overlay's state machine. It first runs the shared
 *           state reset at 0x800A68A4, stores 1 into the shared effect mode
 *           byte 0x801483C3, resolves the form's texture handle through
 *           0x801502D0 from the per-form byte table 0x800B4C90 indexed by the
 *           form code 0x801463C9, and copies eight bytes of that handle into
 *           the shared descriptor slot 0x80149298 through 0x801501E4. It then
 *           queues one battle event row with 0x801DE560(1, 1, 0, 0x3C,
 *           0x80149298). When the form code at 0x801463C9 is 3, 0xB or 0xD it
 *           increments the work object's byte 2 with a byte-width
 *           read-modify-write, selecting the other dispatch phase. It then
 *           sets the work object's countdown byte 9 to 0x1E when the acting
 *           battler's work record carries a nonzero class byte +0x79
 *           (0x80145F09 + 0x80146384 * 0x140) and to 3 when that byte is zero,
 *           each arm reading the scratchpad cell itself, and finally advances
 *           the work object's handler byte 1 by one. It takes no arguments,
 *           returns nothing, and its 0x28-byte frame keeps $ra at 0x20 and the
 *           two reloaded-cell bases at 0x1C and 0x18.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupEffectQueueEvent(void) {
  u32 handle;
  u8 *form;

  form = &dragonFormCode;
  func_800A68A4();
  battleEffectModeState = 1;
  handle = resolveTextHandle(D_800B4C90[*form]);
  copyBoundedString(D_80149298, (void *)handle, 8);
  func_801DE560(1, 1, 0, 0x3C, (u32)D_80149298);
  if (*form == 3 || *form == 0xB || *form == 0xD) {
    g_battle_work[2]++;
  }
  if (workRecordField79Table[D_80146384 * 0x140] == 0) {
    g_battle_work[9] = 3;
  } else {
    g_battle_work[9] = 0x1E;
  }
  g_battle_work[1]++;
}
