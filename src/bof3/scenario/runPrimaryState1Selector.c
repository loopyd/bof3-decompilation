#include "bof3/bof3.h"

/* Shared scenario progress byte of the main executable: every waiting arm of
 * this body compares it against a constant and the first arm stores 1 in it. */
extern u8 g_ScenarioProgress;
/* Shared scenario flag word of the main executable, passed whole to the shared
 * flag-bit setter. */
extern u32 D_8014686C;
/* Shared mode halfword of the main executable: the closing arm raises its 0x80
 * bit. */
extern u16 D_80146258;
/* Shared front-end allocator answer byte: the four claim arms publish the
 * index findFreeRecord answers there and re-read it for every record store,
 * because a store through the record table may alias the slot itself. */
extern u8 scratchpadTypeFlagsTable[]; /* @source 0x1F800000 @kind data */
extern u8 D_80146874;
extern u8 D_80146875;
/* Shared halfword countdown sub-state 5 arms with 0x20 and sub-state 6 ticks. */
extern u16 frontStepCountdownState;
/* Shared effect bank byte and the two tint channel bytes the sequence arms
 * seed. */
extern u8 frontRequestKindState;
extern u8 pendingEntryModeState;
extern u8 D_80143F1F;
/* Shared coordinate halfword the fifth sub-state copies into the seeded row. */
extern s16 D_801492DA;
/* Shared mode-index array of the main executable sub-state 4 hands to the
 * shared flag helper. */
extern u8 fieldRecordIndexTable[]; /* @source 0x80181B10 */
/* Shared flag word of the main executable sub-state 4 clears.
 * @source 0x80145548 @kind data */
extern u32 D_80145548;

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-forms the base and adds the scaled
 * row offset for each access.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 5, the entry handler selector seeded with 0x14 by the three progress
 * claim arms and with 0x13 by the fifth sub-state.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 9, the entry state byte seeded with 0xF0 by the fifth sub-state.
 * @source 0x80143FD1 @kind unknown
 */
extern u8 frontEntryValueTable[];
/* Row word 0x64, the fourth word of the seeded row.
 * @source 0x8014402C @kind unknown
 */
extern u8 entryOriginXTable[];
/* Row word 0x68, the fifth word of the seeded row.
 * @source 0x80144030 @kind unknown
 */
extern u8 entryOriginYTable[];
/* Row word 0x6C, the sixth word of the seeded row.
 * @source 0x80144034 @kind unknown
 */
extern u8 entryOriginZTable[];

/* Front-end record allocator of the shared main-executable data segment: it
 * answers the index of the next free 0x74-byte row at 0x80143FC8, or 0xFF when
 * every row is occupied. Splat binds its address through this target's
 * generated undefined_funcs_auto.txt. */
u8 findFreeRecord(void); /* @source 0x8019601C */
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
    u32 context_b, u8 context_kind);
/* Shared cue-and-mode helper at 0x801BE1B0. */
void func_801BE1B0(u32 arg0);
/* Shared scenario flag-word bit helper at 0x8015B580. */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
/* Shared cue-and-mode helper the three progress claim arms run once the row is
 * seeded. */
void queueFrontendCue(s32 arg0); /* @source 0x8015DF18 */
/* Shared skill/flag helper sub-state 4 runs before it clears the two flag
 * bits. */
void checkAbilityGrant(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x801651DC */

/* @source 0x801F9338
 * @behavior Word 1 (the word stored at 0x801FCFE4) of the nine-word primary
 * state handler table at 0x801FCFE0 that dispatchPrimaryStateHandler
 * (0x801F92F4) indexes with the signed shared primary state byte D_80146874
 * and invokes with no arguments, so no in-image jal targets this address and
 * that table word is its only reference in this payload. It switches on the
 * shared sub-state byte D_80146875 through the eight-entry absolute jump table
 * jtbl_801F6C04_main at 0x801F6C04 in this payload leading table data, bounded
 * by sltiu against 8, and any other value returns without a store. Every
 * shared cell is written through its own canonical label, so the original
 * re-forms the shared base for each store and no local pointer survives across
 * a call.
 * Sub-state 0 runs the shared helper func_801BE1B0(0), stores 1 in the shared
 * progress byte g_ScenarioProgress and advances to 1. Sub-states 1, 2 and 3
 * each wait for that progress byte to read 0x28, 0x29 and 0x2A respectively,
 * then ask the shared allocator findFreeRecord for a front-end record index,
 * publish that index in scratchpad byte 0 and, unless the byte reads 0xFF, seed
 * the 0x74-byte record it selects with byte 0 = 1 and byte 5 = 0x14, run
 * queueFrontendCue(0x203) and advance to the next sub-state. Sub-state 4 waits for
 * the progress byte to read 0x32, then runs checkAbilityGrant(0x97,
 * fieldRecordIndexTable[0], 0, 0), clears flag bit 0 of D_80145548 and raises flag bit 1
 * of D_8014686C through setSharedFlagBit, requests front selector context seed
 * 0x2D with the context words 0x280000 and 0x350000 and kind 0x86 through
 * resolveFrontSelection, stores 0x2F in D_80143F1F and 0xFF in frontRequestKindState and
 * advances to 5. Sub-state 5 claims and seeds the record the same way, with
 * byte 5 = 0x13, word 0x64 = -0x31A, word 0x68 = the shared coordinate
 * halfword D_801492DA, word 0x6C = 0x360 and byte 9 = 0xF0, arms the shared
 * countdown frontStepCountdownState with 0x20 and advances to 6. Sub-state 6 ticks that
 * countdown while it is non-zero and advances to 7 once it reads zero.
 * Sub-state 7 waits for the progress byte to read 2, raises flag bit 2 of
 * D_8014686C and bit 0x80 of D_80146258, requests seed 0x27 with the context
 * words 0x290000 and 0x270000 and kind 5 through resolveFrontSelection, stores
 * 0xFF in frontRequestKindState and 0 in pendingEntryModeState, sets the primary state byte
 * D_80146874 to 3 and returns the sub-state byte to 0.
 * It takes no arguments and returns nothing; its 0x18-byte frame only keeps
 * $ra across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState1Selector(void) {
  u8 *slot;
  u8 index;
  u16 *countdown;

  switch (D_80146875) {
  case 0:
    func_801BE1B0(0);
    g_ScenarioProgress = 1;
    D_80146875 = 1;
    break;
  case 1:
    if (g_ScenarioProgress != 0x28u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x14;
      queueFrontendCue(0x203);
    }
    D_80146875 = 2;
    break;
  case 2:
    if (g_ScenarioProgress != 0x29u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x14;
      queueFrontendCue(0x203);
    }
    D_80146875 = 3;
    break;
  case 3:
    if (g_ScenarioProgress != 0x2Au) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x14;
      queueFrontendCue(0x203);
    }
    D_80146875 = 4;
    break;
  case 4:
    if (g_ScenarioProgress != 0x32u) {
      break;
    }
    checkAbilityGrant(0x97, fieldRecordIndexTable[0], 0, 0);
    setSharedFlagBit((u32)&D_80145548, 0);
    setSharedFlagBit(D_8014686C, 1);
    resolveFrontSelection(0x2D, 0x280000, 0x350000, 0x86);
    D_80143F1F = 0x2F;
    frontRequestKindState = 0xFF;
    D_80146875 = 5;
    break;
  case 5:
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
      *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x31A;
      *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0x360;
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0xF0;
    }
    frontStepCountdownState = 0x20;
    D_80146875 = 6;
    break;
  case 6:
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_80146875 = 7;
    break;
  case 7:
    if (g_ScenarioProgress != 2u) {
      break;
    }
    setSharedFlagBit(D_8014686C, 2);
    D_80146258 |= 0x80;
    resolveFrontSelection(0x27, 0x290000, 0x270000, 5);
    frontRequestKindState = 0xFF;
    pendingEntryModeState = 0;
    D_80146874 = 3;
    D_80146875 = 0;
    break;
  }
}
