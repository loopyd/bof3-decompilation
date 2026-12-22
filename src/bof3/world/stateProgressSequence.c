#include "bof3/bof3.h"

/* Shared front-end progress byte this overlay steps. The dispatch reads it with
 * lb, so it is declared signed here while every arm stores it with a plain byte
 * store. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared front-end state-entry byte the release arms clear. */
extern u8 uiMode; /* @source 0x801448EB @kind data */

/* Shared halfword countdown the wait arms arm and tick. */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind data */

/* Shared main-RAM bytes the wait arms compare and the release arms read. */
extern u8 D_80146867; /* @source 0x80146867 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 viewGateState; /* @source 0x80149332 @kind data */

/* Shared main-RAM flag bank, outside this overlay payload. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared world-flags halfword and shared status byte the arms touch. */
extern u16 D_80146258; /* @source 0x80146258 @kind unknown */
extern u8 D_801490A8;  /* @source 0x801490A8 @kind unknown */

/* Shared front-end record tables of the main executable: the 0x74-byte row
 * table at 0x80143FC8 and the three word channels at +0x64, +0x68 and +0x6C.
 * The write arms below keep each field on its own absolute symbol and index
 * every address with one byte offset. */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind unknown */
extern u8 frontEntryHandlerState[]; /* @source 0x80143FCD @kind unknown */
extern u8 D_80143FCE[]; /* @source 0x80143FCE @kind unknown */
extern u8 frontEntryValueTable[]; /* @source 0x80143FD1 @kind unknown */
extern u8 D_80143FF6[]; /* @source 0x80143FF6 @kind unknown */
extern u8 D_80143FF8[]; /* @source 0x80143FF8 @kind unknown */
extern u8 entryOriginXTable[]; /* @source 0x8014402C @kind data */
extern u8 entryOriginYTable[]; /* @source 0x80144030 @kind data */
extern u8 entryOriginZTable[]; /* @source 0x80144034 @kind data */

/* Scratchpad byte 0 holds the last claimed front-end record index for the
 * allocator arms, matching the other claim lifts of this family. */
extern u8 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind unknown */

/* Shared camera coordinate words of the main executable. */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */

/* Shared cell words written by the wait arms, the signed halfword copied into
 * the claimed record word +0x68, and the two shared mode bytes read by the
 * early arms. */
extern u32 renderPairXState; /* @source 0x80149308 @kind data */
extern u32 D_8014930C; /* @source 0x8014930C @kind data */
extern u16 viewScaleState; /* @source 0x8014932E @kind data */
extern s16 D_801492DA; /* @source 0x801492DA @kind data */
extern u8 D_80181BD6;  /* @source 0x80181BD6 @kind data */
extern u8 D_80181BD7;  /* @source 0x80181BD7 @kind data */

/* Shared halfword counter and the cells the final arm touches. */
extern u16 D_801460F2; /* @source 0x801460F2 @kind data */
extern u16 D_80146232; /* @source 0x80146232 @kind data */

/* Shared cell word the final arm splits into its low 12 bits and a 4-bit
 * table index, plus the 16-byte overlay table it indexes. */
extern u16 D_80145AA4;  /* @source 0x80145AA4 @kind data */
extern u8 D_801F64B8[]; /* @source 0x801F64B8 @kind data */

/* Shared services of the main executable, outside this payload. */
u8 findFreeRecord(void); /* @source 0x8019601C */
void func_801BE1B0(u32 arg0);
void setSharedFlagBit(void* flag_bank, s32 bit_index); /* @source 0x8015B580 */
void clearSharedFlagBit(void* flag_bank, s32 bit_index); /* @source 0x8015B5A8 */
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void startFrontendAction(s32 action_id); /* @source 0x80150224 */

/* @source 0x801F4B58
 * @behavior Steps the shared front-end progress byte fairyProgress through this
 *           overlay 61-slot jump table at 0x801F2C04, whose slots other than 0,
 *           1, 5, 6, 10, 11, 15, 16, 20, 21, 25, 26, 29, 30, 40 through 45, 50,
 *           52, 53, 55 and 60 return untouched. Progress 0 runs
 *           func_801BE1B0(0) and advances to 1; progress 5, 10, 15, 20 and 25
 *           run func_801BE1B0 with 1, 4, 5, 8 and 9 and advance to 6, 0xB,
 *           0x10, 0x15 and 0x1A. Progress 1, 6, 11, 16, 21 and 26 wait for
 *           D_80146867 to read 0x24 or 0x44 or 0x64 as their pair selects, set
 *           flag 0x55, 0x56 or 0x57 of the shared flag bank through
 *           setSharedFlagBit and request a front selector context through
 *           func_8019FA28 with selection 0xAA and the pair and kind each arm
 *           carries, then advance to 0x1E. Progress 29 waits for D_80146867 to
 *           clear, raises bits 0x1010 of D_80146258, calls clearSharedFlagBit on the
 *           same flag bank with 0x57 and advances to 0x35; progress 30 waits
 *           for that byte to clear, calls clearSharedFlagBit on flags 0x55, 0x56 and
 *           0x57 and clears uiMode and fairyProgress. Progress 40 claims a
 *           front-end record through findFreeRecord and, unless the answer is
 *           0xFF, seeds its 0x74-byte row with occupancy 1, handler 0x7D, the
 *           two halfwords 0x64 at +0x2E and +0x30 and the byte D_801490A8 - 0xB
 *           at +6, then clears frontendCountdownState and advances to 0x29. Progress 41
 *           requires frontendCountdownState to read 1 and claims and seeds a row with
 *           handler 0x13, the words 0, D_801492DA and 0 at +0x64, +0x68 and
 *           +0x6C and byte 0x70 at +9 after publishing the word 0x1A0000,
 *           0x910000 and the scaled byte D_80181BD6, then advances to 0x2A;
 *           when frontendCountdownState reads 0xFF it advances to 0x2D instead. Progress 42
 *           waits for viewGateState to clear, arms frontendCountdownState with 0x1E and
 *           advances to 0x2B. Progress 43 ticks frontendCountdownState and, at zero, re-arms
 *           it with 0x1E and advances to 0x2C. Progress 44 ticks the same
 *           countdown and, at zero, publishes D_80181BD7 scaled, sharedPositionXState and
 *           sharedPositionYState into 0x8014932E, 0x80149308 and 0x8014930C, claims and
 *           seeds a row with handler 0x13, words -0x2AA, D_801492DA and 0x200
 *           and byte 0x38 at +9, and advances to 0x2D. Progress 45 and 55 wait
 *           for viewGateState or D_80143BB0 to clear or leave 2, release through
 *           releaseFrontendOverlay and clear the state pair. Progress 50 requests area
 *           action 0xA through startFrontendAction, latches D_80143BB0 to 2 and
 *           advances to 0x33. Progress 52 releases through releaseFrontendOverlay, runs
 *           func_801BE1B0(0xC) and advances to 0x35. Progress 53 while
 *           D_80143BB0 is zero saves the D_80145AA4 halfword into scratchpad
 *           halfword 0, keeps its low 12 bits and ORs the table byte
 *           D_801F64B8[high 4 bits] shifted back into bits 12 through 15.
 *           Progress 60 releases, clears the state pair, increments the
 *           halfword D_801460F2 and D_80146232 and clears bits 0x0010 and 0x1000
 *           of D_80146258 with the 0xEFEF mask. Takes no arguments, returns
 *           nothing and keeps a 0x18-byte frame holding ra at 0x14 and s0 at
 *           0x10.
 *
 * Name evidence: the only caller-side description of this span is the exact
 * audioSidePackedRanges lift of the same target, which records the step handler
 * at 0x801F4B58 whose jump table at 0x801F2C04 indexes 0x3D progress steps
 * ending at 0x3C. The shared fairyProgress byte is the front-end progress cell
 * the sibling dispatchers dispatchEntryMode, dispatchEntryProgress and
 * dispatchEntryStages switch on, and this body sequences the same progress
 * values through claim, wait, release and draw setup steps, so it carries the
 * progress-sequence role.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgressSequence(void) {
  switch (fairyProgress) {
  case 0:
    func_801BE1B0(0);
    fairyProgress = 1;
    break;
  case 1:
    if (D_80146867 != 0x24) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x55);
    func_8019FA28(0xAA, 0x60000, 0x3F0000, 0x82);
    fairyProgress = 0x1E;
    break;
  case 5:
    func_801BE1B0(1);
    fairyProgress = 6;
    break;
  case 6:
    if (D_80146867 != 0x24) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x55);
    func_8019FA28(0xAA, 0x40000, 0x750000, 0x83);
    fairyProgress = 0x1E;
    break;
  case 10:
    func_801BE1B0(4);
    fairyProgress = 0xB;
    break;
  case 11:
    if (D_80146867 != 0x44) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x56);
    func_8019FA28(0xAA, 0x100000, 0x5D0000, 0x86);
    fairyProgress = 0x1E;
    break;
  case 15:
    func_801BE1B0(5);
    fairyProgress = 0x10;
    break;
  case 16:
    if (D_80146867 != 0x44) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x56);
    func_8019FA28(0xAA, 0xA0000, 0x930000, 0x87);
    fairyProgress = 0x1E;
    break;
  case 20:
    func_801BE1B0(8);
    fairyProgress = 0x15;
    break;
  case 21:
    if (D_80146867 != 0x64) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x57);
    func_8019FA28(0xAA, 0x170000, 0x5D0000, 0x8A);
    fairyProgress = 0x1E;
    break;
  case 25:
    func_801BE1B0(9);
    fairyProgress = 0x1A;
    break;
  case 26:
    if (D_80146867 != 0x64) {
      break;
    }
    setSharedFlagBit(&exeFlagBank, 0x57);
    func_8019FA28(0xAA, 0x110000, 0x930000, 0x8B);
    fairyProgress = 0x1E;
    break;
  case 29:
    if (D_80146867 != 0) {
      break;
    }
    D_80146258 |= 0x1010;
    clearSharedFlagBit(&exeFlagBank, 0x57);
    fairyProgress = 0x35;
    break;
  case 30:
    {
      u8* bank;

      if (D_80146867 != 0) {
        break;
      }
      bank = &exeFlagBank;
      clearSharedFlagBit(bank, 0x55);
      clearSharedFlagBit(bank, 0x56);
      clearSharedFlagBit(bank, 0x57);
      uiMode = 0;
      fairyProgress = 0;
    }
    break;
  case 40:
    {
      u8 record_index;
      u32 offset;

      record_index = findFreeRecord();
      if (record_index != 0xffu) {
        offset = (u32)record_index * 0x74u;
        recordTable[offset] = 1;
        frontEntryHandlerState[offset] = 0x7D;
        *(u16*)(D_80143FF6 + offset) = 0x64;
        *(u16*)(D_80143FF8 + offset) = 0x64;
        D_80143FCE[offset] = (u8)(D_801490A8 - 0xB);
      }
      frontendCountdownState = 0;
      fairyProgress = 0x29;
    }
    break;
  case 41:
    {
      u8 record_index;
      u8* scratch;
      u32 offset;

      if (frontendCountdownState == 1) {
        renderPairXState = 0x1A0000;
        D_8014930C = 0x910000;
        viewScaleState = (u16)(D_80181BD6 << 3);
        record_index = findFreeRecord();
        scratch = &scratchpadTypeFlagsTable;
        *scratch = record_index;
        if (record_index != 0xffu) {
          recordTable[(u32)record_index * 0x74u] = 1;
          frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)*scratch * 0x74u) = 0;
          *(s32*)(entryOriginYTable + (u32)*scratch * 0x74u) =
              (s32)(s16)D_801492DA;
          *(s32*)(entryOriginZTable + (u32)*scratch * 0x74u) = 0;
          offset = (u32)*scratch * 0x74u;
          frontEntryValueTable[offset] = 0x70;
        }
        fairyProgress = 0x2A;
      }
      if (frontendCountdownState == 0xFF) {
        fairyProgress = 0x2D;
      }
    }
    break;
  case 42:
    if (viewGateState != 0) {
      break;
    }
    frontendCountdownState = 0x1E;
    fairyProgress = 0x2B;
    break;
  case 43:
    {
      u16* counter;

      counter = (u16*)&frontendCountdownState;
      if (--*counter != 0) {
        break;
      }
      *counter = 0x1E;
      fairyProgress = 0x2C;
    }
    break;
  case 44:
    {
      u16* counter;
      u8 record_index;
      u8* scratch;
      u32 offset;

      counter = (u16*)&frontendCountdownState;
      if (--*counter != 0) {
        break;
      }
      viewScaleState = (u16)(D_80181BD7 << 3);
      renderPairXState = sharedPositionXState;
      D_8014930C = sharedPositionYState;
      record_index = findFreeRecord();
      scratch = &scratchpadTypeFlagsTable;
      *scratch = record_index;
      if (record_index != 0xffu) {
        recordTable[(u32)record_index * 0x74u] = 1;
        frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13;
        *(s32*)(entryOriginXTable + (u32)*scratch * 0x74u) = -0x2AA;
        *(s32*)(entryOriginYTable + (u32)*scratch * 0x74u) = (s32)(s16)D_801492DA;
        *(s32*)(entryOriginZTable + (u32)*scratch * 0x74u) = 0x200;
        offset = (u32)*scratch * 0x74u;
        frontEntryValueTable[offset] = 0x38;
      }
      fairyProgress = 0x2D;
    }
    break;
  case 45:
    if (viewGateState != 0) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 50:
    startFrontendAction(0xA);
    D_80143BB0 = 2;
    fairyProgress = 0x33;
    break;
  case 52:
    releaseFrontendOverlay();
    func_801BE1B0(0xC);
    fairyProgress = 0x35;
    break;
  case 53:
    {
      u16* cell;
      u16 value;
      u16 low;

      if (D_80143BB0 != 0) {
        break;
      }
      cell = &D_80145AA4;
      value = *cell;
      low = (u16)(value & 0xFFF);
      SPAD_REF(u16, 0u) = value;
      *cell = low;
      *cell = (u16)(low | (D_801F64B8[value >> 12] << 12));
    }
    break;
  case 55:
    if (D_80143BB0 == 2) {
      break;
    }
    releaseFrontendOverlay();
    uiMode = 0;
    fairyProgress = 0;
    break;
  case 60:
    {
      u16* counter;
      u16 value;

      releaseFrontendOverlay();
      counter = &D_801460F2;
      value = *counter;
      uiMode = 0;
      fairyProgress = 0;
      *counter = (u16)(value + 1);
      D_80146232 = (u16)(D_80146232 + 1);
      D_80146258 &= 0xEFEF;
    }
    break;
  }
}
