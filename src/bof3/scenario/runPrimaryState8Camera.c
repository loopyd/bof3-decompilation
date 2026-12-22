#include "bof3/bof3.h"

/* Shared scenario progress byte of the main executable: the waiting arms of
 * this body compare it against a constant, sub-state 18 adds one to it and
 * sub-state 20 clears it. */
extern u8 g_ScenarioProgress;
/* Shared front-end mode byte of the main executable: mode 2 is the only value
 * that lets sub-state 0 advance, and sub-state 1 acts while it reads anything
 * else. */
extern u8 D_80143BB0;
/* Shared front selector halfword of the main executable: sub-state 0 waits for
 * it to read 1. */
extern u16 D_801490A8;
/* Shared mode halfword of the main executable: sub-state 1 clears its 0x100
 * bit. */
extern u16 D_80146258;
/* Shared scenario flag word of the main executable, passed whole to the shared
 * flag-bit setter. */
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
/* Shared halfword countdown sub-states 2, 5, 6, 7 through 13 and 18 tick, and
 * sub-states 4, 5 and 17 arm. */
extern u16 frontStepCountdownState;
/* Shared effect bank byte the sequence arms arm and clear, and the shared
 * mode-index byte sub-state 16 hands to the shared cue helper. */
extern u8 D_8014832E;
extern u8 frontSelectionState; /* @source 0x80145029 */
/* Shared counter halfword sub-state 5 advances by 0x40 together with the
 * status byte that selects mode 2. */
extern u16 D_8014932C;
extern u8 D_80149333;
/* Shared effect pair sub-state 17 writes before running the shared effect
 * chain. */
extern s32 renderPairXState; /* @source 0x80149308 */
extern s32 D_8014930C;
/* Shared coordinate halfword the two seeding arms copy into the seeded
 * record. */
extern s16 D_801492DA;
/* Shared flag word of the main executable the closing arm clears.
 * @source 0x80145548 @kind data */
extern u32 D_80145548;
/* Shared front-end allocator answer byte: the claim arms publish the index
 * findFreeRecord answers there and re-read it for every record store, because a
 * store through the record table may alias the slot itself. */
extern u8 scratchpadTypeFlagsTable[]; /* @source 0x1F800000 @kind data */

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses every field through its own
 * absolute symbol, because the original re-forms the base and adds the scaled
 * row offset for each access.
 * @source 0x80143FC8 @kind unknown
 */
extern u8 recordTable[];
/* Row byte 5, the entry handler selector seeded with 0x13 by the two 0x10 and
 * 0x15 seeding arms, with 0x23 by sub-state 10 and with 0x25 by sub-state 19.
 * @source 0x80143FCD @kind unknown
 */
extern u8 frontEntryHandlerState[];
/* Row byte 9, the entry state byte seeded with 0x10 by sub-state 4 and with
 * 0x3C by the shared 0x15 arm.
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
/* Shared transition helper the 3 arm runs with its four arguments. */
void func_8015D4F8(u8 arg0, u8 arg1, s32 arg2, s32 arg3);
/* Shared cue-and-mode helper at 0x801BE1B0. */
void func_801BE1B0(u32 arg0);
/* Shared local-mode helper the countdown arm runs with mode 1. */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC */
/* Shared two-word effect chain helper. */
void func_80153DE8(void);
/* Shared sound-cue helper. */
void queueFrontendCue(s32 arg0); /* @source 0x8015DF18 */
/* Shared sound cue and timer helper pair. */
void triggerFrontendSelectionCue(u8 arg0, s32 arg1, s32 arg2); /* @source 0x80161CD0 */
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */
/* Shared scenario flag-word bit-set helper at 0x8015B580. */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
/* Shared overlay release helper at 0x8015C058. */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
/* Shared overlay teardown helper the closing arm ends with. */
void func_801A78F8(void);
/* Overlay work-slot spawner at 0x801FC1D0: places one overlay object in the
 * work slot selected by its argument. */
s32 claimSlotIndexedPosition(s32 arg0);
/* Overlay camera step helpers the countdown arms run: the first indexes the
 * four signed steps at 0x801FD004, the second the two alternating steps at
 * 0x801FD008, both with the shared countdown. */
void stateAdvanceCameraPulse(void);
void stateAdvanceCameraToggle(void);

/* @source 0x801FB8A4
 * @behavior Word 8 (the word stored at 0x801FD000) of the nine-word primary
 * state handler table at 0x801FCFE0 that dispatchPrimaryStateHandler
 * (0x801F92F4) indexes with the signed shared primary state byte D_80146874
 * and invokes with no arguments, so no in-image jal targets this address and
 * that table word is its only reference in this payload. It switches on the
 * shared sub-state byte D_80146875 through the twenty-one-entry absolute jump
 * table jtbl_801F6E1C_main at 0x801F6E1C in this payload leading table data,
 * bounded by sltiu against 0x15, and any other value returns without a store.
 * Every shared cell is written through its own canonical label, so the
 * original re-forms the shared base for each store and no local pointer
 * survives across a call.
 * Sub-state 0 advances to 1 once the front-end mode byte D_80143BB0 reads 2
 * and the selector halfword D_801490A8 reads 1. Sub-state 1, while the mode
 * byte reads anything but 2, resets the primary state byte D_80146874 and the
 * sub-state byte and clears bit 0x100 of the shared mode halfword D_80146258.
 * Sub-state 2 ticks the countdown frontStepCountdownState while it reads non-zero and
 * advances to 3 once it reads zero. Sub-state 3 runs func_8015D4F8(0, 0, 0x64,
 * 0x20) and func_801BE1B0(0) and advances to 4. Sub-state 4, once progress
 * reads 0x10, asks the shared allocator findFreeRecord for a front-end record
 * index, publishes that index in scratchpad byte 0 and, unless the byte reads
 * 0xFF, seeds the 0x74-byte record it selects: byte 0 = 1, byte 5 = 0x13, word
 * 0x64 = -0x344, word 0x68 = the shared coordinate halfword D_801492DA, word
 * 0x6C = 0x192 and byte 9 = 0x10, every store after the first re-reading the
 * index from scratchpad byte 0; it then arms the countdown with 0x10 and
 * advances to 5 on both paths. Sub-state 5, once progress reads 0x13, ticks the
 * countdown and, while it reads non-zero, reads the shared counter halfword
 * D_8014932C, stores 2 in the shared status byte D_80149333 and stores the
 * counter plus 0x40 back; once the countdown reads zero it arms it with 6 and
 * advances to 6. Sub-state 6 ticks the countdown and advances to 7 once it
 * reads zero. Sub-state 7 reads the countdown into one narrow local: at 0x20 it
 * queues cue 0x201 and advances to 8, otherwise, when the low two bits of the
 * countdown read 3, it claims two work slots through
 * claimSlotIndexedPosition(0) and claimSlotIndexedPosition(1), steps
 * stateAdvanceCameraPulse and adds one to the countdown. Sub-state 8 waits for
 * countdown 0x30 and then advances to 9, otherwise it claims the same two slots
 * when bit 0 of the countdown is set, steps stateAdvanceCameraToggle and adds
 * one to the countdown. Sub-state 9 waits for countdown 0x50 and then queues
 * cue 0x201 and advances to 0xA, with the same claims, toggle and increment
 * arm otherwise. Sub-state 10 waits for countdown 0x90 and then queues cue
 * 0x204, advances to 0xB, asks the allocator for a front-end record index,
 * publishes it in scratchpad byte 0 and, unless it reads 0xFF, seeds byte 0 =
 * 1 and byte 5 = 0x23 of the record it selects; otherwise it takes the same
 * claims, toggle and increment arm. Sub-state 11 waits for countdown 0xA0 and
 * then advances to 0xC and queues cues 0x201 and 0x205, otherwise the same
 * claims, toggle and increment arm. Sub-state 12 waits for countdown 0x110 and
 * then queues cues 0x202 and 0x206 and advances to 0xD, otherwise the same
 * claims, toggle and increment arm. Sub-state 13 waits for countdown 0x130 and
 * then advances to 0xE, otherwise it claims the two work slots when the low
 * two bits of the countdown read 1, steps stateAdvanceCameraToggle and adds
 * one to the countdown. Sub-states 14 and 15 share one arm: at progress 0x15
 * they seed a selected record like sub-state 4 with byte 5 = 0x13, word 0x64 =
 * -0x2AA, word 0x68 = the shared coordinate halfword D_801492DA, word 0x6C =
 * 0x200 and byte 9 = 0x3C, then advance to 0x10; while progress stays below
 * 0x15 they claim the same two work slots through claimSlotIndexedPosition(0)
 * and claimSlotIndexedPosition(1) and do not advance. Sub-state 16, once
 * progress reads 0x17, clears the effect bank byte D_8014832E, runs
 * triggerFrontendSelectionCue(frontSelectionState, 0x64, 8) and advances to 0x11. Sub-state 17 stores
 * 0x240000 and 0x4A0000 in renderPairXState and D_8014930C, runs func_80153DE8,
 * arms the countdown with 0xA and advances to 0x12. Sub-state 18 ticks the
 * countdown and, once it reads zero, arms the effect bank byte with 0x1F, runs
 * setFrontLocalMode(1), adds one to the progress byte, runs activateFrontendSelection(0x49,
 * 0x64, 8) and advances to 0x13. Sub-state 19, once progress reads 0x1C, asks
 * the allocator for a front-end record index, publishes it in scratchpad byte
 * 0 and, unless it reads 0xFF, seeds byte 0 = 1 and byte 5 = 0x25 of the
 * record it selects, then advances to 0x14. Sub-state 20, once progress reads
 * 0x27, runs triggerFrontendSelectionCue(0x49, 0x64, 8), activateFrontendSelection(0x51, 0x64, 8),
 * setSharedFlagBit(D_8014686C, 0x1E), setSharedFlagBit((u32)&D_80145548, 6) and
 * releaseFrontendOverlay, clears the progress byte, the primary state byte and the
 * sub-state byte and ends with func_801A78F8.
 * It takes no arguments and returns nothing; its 0x18-byte frame keeps $ra and
 * $s0, which the countdown arms hold the countdown address in while they tick
 * it and the closing arm holds the progress byte address in across its calls.
 * Its 0x92C bytes have no second copy in the tree: a whole-span search over
 * every payload under out/binaries finds only this span at its own offset
 * 0x4CA4, and the body also embeds this payload's own jump-table base
 * 0x801F6E1C and its three target-local callees claimSlotIndexedPosition,
 * stateAdvanceCameraPulse and stateAdvanceCameraToggle, so the clone lever is
 * declined and every literal here was written from this span's own bytes. The
 * nearest shape donors are the same target's word 7 handler
 * runPrimaryState7Countdown (0x801FB268), word 6 handler
 * runPrimaryState6Selector (0x801FABA8) and word 4 handler
 * runPrimaryState4Selector (0x801FA0A4): their jump-table switch, countdown
 * ticks, progress waits, scratchpad claim arms and effect-pair arms supplied
 * the statement order and operand spelling here. A first seed holding the
 * countdown and progress pointers in function-scope locals emitted 589
 * instructions: those pointers were allocated the only saved register across
 * the countdown arms that call, and the arms without a call re-materialised
 * their fixed addresses. Giving each countdown arm its own block-scoped
 * pointer and storing through it, and giving the progress increment of
 * sub-state 18 its own pointer local, measured clause-for-clause exact at 587
 * of 587 instructions and 2348 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState8Camera(void) {
  u8 *slot;
  u8 index;
  u16 count;
  u16 value;

  switch (D_80146875) {
  case 0:
    if (D_80143BB0 != 2u) {
      break;
    }
    if (D_801490A8 != 1u) {
      break;
    }
    D_80146875 = 1;
    break;
  case 1:
    if (D_80143BB0 != 2u) {
      D_80146874 = 0;
      D_80146875 = 0;
      D_80146258 = D_80146258 & 0xFEFF;
    }
    break;
  case 2: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_80146875 = 3;
    break;
  }
  case 3:
    func_8015D4F8(0, 0, 0x64, 0x20);
    func_801BE1B0(0);
    D_80146875 = 4;
    break;
  case 4:
    if (g_ScenarioProgress != 0x10u) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
      *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x344;
      *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0x192;
      frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x10;
    }
    frontStepCountdownState = 0x10;
    D_80146875 = 5;
    break;
  case 5: {
    u16 *countdown;

    if (g_ScenarioProgress != 0x13u) {
      break;
    }
    countdown = &frontStepCountdownState;
    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      count = D_8014932C;
      D_80149333 = 2;
      D_8014932C = (u16)(count + 0x40);
      break;
    }
    *countdown = 6;
    D_80146875 = 6;
    break;
  }
  case 6: {
    u16 *countdown = &frontStepCountdownState;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_80146875 = 7;
    break;
  }
  case 7: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x20u) {
      queueFrontendCue(0x201);
      D_80146875 = 8;
      break;
    }
    if ((value & 3u) == 3u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraPulse();
    *countdown = *countdown + 1;
    break;
  }
  case 8: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x30u) {
      D_80146875 = 9;
      break;
    }
    if ((value & 1u) != 0u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 9: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x50u) {
      queueFrontendCue(0x201);
      D_80146875 = 0xA;
      break;
    }
    if ((value & 1u) != 0u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 10: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x90u) {
      queueFrontendCue(0x204);
      D_80146875 = 0xB;
      index = findFreeRecord();
      slot = scratchpadTypeFlagsTable;
      slot[0] = index;
      if (index != 0xFFu) {
        recordTable[(u32)index * 0x74u] = 1;
        frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x23;
      }
      break;
    }
    if ((value & 1u) != 0u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 11: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0xA0u) {
      D_80146875 = 0xC;
      queueFrontendCue(0x201);
      queueFrontendCue(0x205);
      break;
    }
    if ((value & 1u) != 0u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 12: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x110u) {
      queueFrontendCue(0x202);
      queueFrontendCue(0x206);
      D_80146875 = 0xD;
      break;
    }
    if ((value & 1u) != 0u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 13: {
    u16 *countdown = &frontStepCountdownState;

    value = *countdown;
    if (value == 0x130u) {
      D_80146875 = 0xE;
      break;
    }
    if ((value & 3u) == 1u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    stateAdvanceCameraToggle();
    *countdown = *countdown + 1;
    break;
  }
  case 14:
  case 15:
    if (g_ScenarioProgress == 0x15u) {
      index = findFreeRecord();
      slot = scratchpadTypeFlagsTable;
      slot[0] = index;
      if (index != 0xFFu) {
        recordTable[(u32)index * 0x74u] = 1;
        frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x13;
        *(s32 *)(entryOriginXTable + (u32)slot[0] * 0x74u) = -0x2AA;
        *(s32 *)(entryOriginYTable + (u32)slot[0] * 0x74u) = D_801492DA;
        *(s32 *)(entryOriginZTable + (u32)slot[0] * 0x74u) = 0x200;
        frontEntryValueTable[(u32)slot[0] * 0x74u] = 0x3C;
      }
      D_80146875 = 0x10;
      break;
    }
    if (g_ScenarioProgress < 0x15u) {
      claimSlotIndexedPosition(0);
      claimSlotIndexedPosition(1);
    }
    break;
  case 16:
    if (g_ScenarioProgress != 0x17u) {
      break;
    }
    D_8014832E = 0;
    triggerFrontendSelectionCue(frontSelectionState, 0x64, 8);
    D_80146875 = 0x11;
    break;
  case 17:
    renderPairXState = 0x240000;
    D_8014930C = 0x4A0000;
    func_80153DE8();
    frontStepCountdownState = 0xA;
    D_80146875 = 0x12;
    break;
  case 18: {
    u16 *countdown = &frontStepCountdownState;
    u8 *progress;

    if (*countdown != 0u) {
      *countdown = *countdown - 1;
      break;
    }
    D_8014832E = 0x1F;
    setFrontLocalMode(1);
    progress = &g_ScenarioProgress;
    *progress = *progress + 1;
    activateFrontendSelection(0x49, 0x64, 8);
    D_80146875 = 0x13;
    break;
  }
  case 19:
    if (g_ScenarioProgress != 0x1Cu) {
      break;
    }
    index = findFreeRecord();
    slot = scratchpadTypeFlagsTable;
    slot[0] = index;
    if (index != 0xFFu) {
      recordTable[(u32)index * 0x74u] = 1;
      frontEntryHandlerState[(u32)slot[0] * 0x74u] = 0x25;
    }
    D_80146875 = 0x14;
    break;
  case 20: {
    u8 *progress = &g_ScenarioProgress;

    if (*progress != 0x27u) {
      break;
    }
    triggerFrontendSelectionCue(0x49, 0x64, 8);
    activateFrontendSelection(0x51, 0x64, 8);
    setSharedFlagBit(D_8014686C, 0x1E);
    setSharedFlagBit((u32)&D_80145548, 6);
    releaseFrontendOverlay();
    *progress = 0;
    D_80146874 = 0;
    D_80146875 = 0;
    func_801A78F8();
    break;
  }
  }
}
