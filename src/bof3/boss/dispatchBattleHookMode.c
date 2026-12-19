#include "bof3/bof3.h"

/* The main executable's field-record table: the exact battle lifts index the
 * base 0x80144968 with a record stride of 0xA4 bytes, so one record is
 * forty-one words. The byte at 0x80181B11 selects one of those records. */
typedef struct Boss01316FieldRecord {
  u32 words_00[41];
} Boss01316FieldRecord;

extern Boss01316FieldRecord characterRecordTable[]; /* @source 0x80144968 @kind unknown */

/* Record index of local battler slot 1. The original spells the address as a
 * byte of its own, one above the fieldRecordIndexTable index array the battle and shop
 * lifts use, so this reference keeps that address instead of indexing the
 * array. */
extern u8 D_80181B11; /* @source 0x80181B11 @kind data */

/* The shared name slot the bounded string copy at 0x801501E4 writes into; the
 * equipment-name lift copies record names here with its own bounded count. */
extern u8 itemNameStrings[]; /* @source 0x801490D8 @kind data */

/* Overlay step countdown byte this payload's data run holds: the installer
 * publishHooksSeedCountdown seeds it and stateStepCountdownFire decrements it;
 * this hook tests it as a guard and clears it. */
extern u8 D_800C26E0; /* @source 0x800C26E0 @kind data */

/* Interior word of the payload data row stepPayloadRow (its +0x24 word), the row
 * the overlay step setup publishes into the same work-record word this
 * function overwrites, so it is referenced as its own data symbol rather than
 * as a row start. */
extern u8 D_800C25FC; /* @source 0x800C25FC @kind data */

/* Shared battle flag byte four above the battle flag halfword 0x801462E8; the
 * sibling lifts of this overlay test its bit 0x40 and set its bits 0x2 and 0x8,
 * and this hook raises bit 0x40 after its countdown-expiry work. */
extern u8 battlePhaseFlagState; /* @source 0x801462ED @kind unknown */

/* Shared acting battler byte at 0x80146374: the shared battle code indexes
 * the battler record arrays with it, so the sibling hooks treat it as the
 * acting record index; this hook takes its mode-1 arm only while it is zero. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */

/* Shared battle target code byte at 0x80146384; this hook tests its 0x40 bit
 * on the mode-1 arm and the sibling step handler writes 4 into it. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared byte the original stores 0 into before starting a front-end action;
 * sibling lifts of this archive family treat it as the target mode byte and
 * its role is not established further here. */
extern u8 battleActionModeState; /* @source 0x80146375 @kind unknown */

/* Shared byte the main program latches to 2 before starting a front-end
 * action; the sibling lifts of this overlay store 2 here before every such
 * call. */
extern u8 D_8014864C; /* @source 0x8014864C @kind data */

/* Shared enemy presence halfwords one 0x118-byte record stride apart in the
 * enemy work segment; this hook tests bit 0x2000 of either on its mode-0 arm. */
extern u16 enemyStatusFlagTable; /* @source 0x801EB6B2 @kind unknown */
extern u16 D_801EB7CA; /* @source 0x801EB7CA @kind unknown */

/* Shared record 0x801EB860 this hook publishes into the scratchpad pointer
 * cell and the current enemy work record pointer at 0x801EB4E8, the cell the
 * sibling setupBattleSumApply also publishes it into. */
extern u8 D_801EB860; /* @source 0x801EB860 @kind unknown */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Scratchpad work-record pointer cell. The original re-reads the cell before
 * each access because the stores through the loaded record may alias the cell,
 * so each access names the symbol instead of keeping a pointer in a local. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* The work record's +0xEC word, the data-row pointer the overlay step setup at
 * 0x800C1D08 publishes and this hook republishes one row further in. */
typedef struct Boss01316WorkTail {
  u8 unk_00[0xEC];
  void *data_row;
} Boss01316WorkTail;

/* Shared main-executable services, each bound by this target's generated
 * undefined_funcs_auto row: 0x80150224 starts a front-end action by id,
 * 0x801D9484 initializes the battle UI bundle slot 0, 0x801501E4 is the
 * bounded string copy, 0x801502D0 resolves a cue texture id, 0x801DE560
 * queues an event row, 0x801C1254 is the shared battle transition helper and
 * 0x8014D6B8 requests a resource by id. */
void startFrontendAction(s32 action); /* @source 0x80150224 */
void func_801D9484(void); /* @source 0x801D9484 */
void copyBoundedString(void *destination, void *source, u32 count); /* @source 0x801501E4 */
u32 resolveTextHandle(u32 texture_id); /* @source 0x801502D0 */
void setupEventDispatchSlot(u8 kind, u8 arg1, u8 arg2, u8 row, u32 texture); /* @source 0x801DE560 */
void func_801C1254(u32 arg0, u32 arg1); /* @source 0x801C1254 */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* @source 0x800C2138
 * @behavior Third member of the battle hook trio publishHooksSeedCountdown
 * installs into the shared battle hook slot 0x801463AC, a byte-masked
 * hook-mode dispatcher. It masks its byte argument with 0xFF, rejects modes
 * 6 and above, scales the mode by four and switches through the six-entry jump
 * table at 0x800C1804 (case 0 -> 0x800C216C, case 1 -> 0x800C21B8, case 2 ->
 * 0x800C2220, cases 3 to 5 -> 0x800C2330); every path returns zero. Mode 0
 * raises bit 0x8 of the shared flag byte 0x801462ED while bit 0x2000 of
 * either enemy presence halfword 0x801EB6B2 or 0x801EB7CA is set, with the
 * first halfword short-circuiting the second. Mode 1, only while the acting
 * battler byte 0x80146374 reads zero, bit 0x40 of 0x80146384 is set and bit
 * 0x1 of 0x801462ED is clear, stores 0 into 0x80146375, latches 2 into
 * 0x8014864C and starts front-end action 0x27 through startFrontendAction. Mode 2,
 * only while bit 0x40 of 0x801462ED is clear and the overlay step countdown
 * byte 0x800C26E0 reads zero, runs the UI battler-name setup sequence: it
 * initializes the battle UI bundle slot 0 through 0x801D9484, copies eight
 * bytes of the field record selected by the local-battler byte 0x80181B11 into
 * the shared name slot 0x801490D8 through 0x801501E4, resolves texture 0x25
 * through 0x801502D0 and queues it through setupEventDispatchSlot as event row
 * kind 2 with halfword 0x2D, clears 0x800C26E0, publishes the shared record
 * 0x801EB860 into both the scratchpad pointer cell 0x1F800044 and the enemy
 * work record pointer cell 0x801EB4E8, runs the shared transition helper
 * 0x801C1254 with 1 and 1, republishes the in-row pointer 0x800C25FC into the
 * +0xEC data-row word of the current enemy work record from 0x801EB4E8,
 * stores 4 into byte 0x29 of the work record published at 0x1F800044,
 * requests resource (work byte +8) plus 4 through 0x8014D6B8 and raises bit
 * 0x40 of 0x801462ED through the same $s0 address the mode-2 guard used. The
 * mode-2 sequence shares its statement order with the exact sibling
 * setupUiBattlerName, adding the 0x801EB860 publication and placing the +0x29
 * store behind the +0xEC data-row store. The 0x20-byte frame keeps $ra at
 * 0x1C and $s0 at 0x18; no jal in the payload names this function, so the
 * installer's slot store is its only reference. The switch emits its six-entry
 * jump table in .rodata, which target.toml places at 0x800C1804 with size
 * 0x18, matching the reviewed tableJumpTargets textbin row.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 dispatchBattleHookMode(u8 mode) {
  u8 *phase_flags;
  Boss01316WorkTail *work;
  u32 texture;

  switch (mode) {
  case 0:
    if ((enemyStatusFlagTable & 0x2000u) != 0 || (D_801EB7CA & 0x2000u) != 0) {
      u8 *flags = &battlePhaseFlagState;

      *flags |= 0x8;
    }
    break;
  case 1:
    if (actingBattlerIndexState == 0 && (D_80146384 & 0x40u) != 0 &&
        (battlePhaseFlagState & 0x1u) == 0) {
      battleActionModeState = 0;
      D_8014864C = 2;
      startFrontendAction(0x27);
    }
    break;
  case 2:
    phase_flags = &battlePhaseFlagState;
    if ((*phase_flags & 0x40u) == 0 && D_800C26E0 == 0) {
      func_801D9484();
      copyBoundedString(itemNameStrings, &characterRecordTable[D_80181B11], 8u);
      texture = resolveTextHandle(0x25u);
      setupEventDispatchSlot(2u, 0u, 0u, 0x2du, texture);
      D_800C26E0 = 0;
      D_1F800044 = &D_801EB860;
      battleCurrentEnemyWork = &D_801EB860;
      func_801C1254(1u, 1u);
      work = (Boss01316WorkTail *)battleCurrentEnemyWork;
      work->data_row = &D_800C25FC;
      D_1F800044[0x29] = 4;
      selectActiveWorkSequence((u8)(D_1F800044[8] + 4));
      *phase_flags |= 0x40;
    }
    break;
  case 3:
  case 4:
  case 5:
    break;
  }
  return 0;
}
