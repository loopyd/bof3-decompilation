#include "bof3/bof3.h"
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 @kind function */

extern u8 scratchpadTypeFlagsTable;
extern u8 recordTable[];
extern u8 frontEntryHandlerState[];
extern u8 D_80143FCE[];
extern u8 frontEntryValueTable[];
extern u8 frontEntryStepTable[]; /* @source 0x80143FD4 */
extern u8 entryPositionYTable[]; /* @source 0x80143FD8 */
extern u8 D_80143FF6[];
extern u8 D_80143FF8[];
extern u8 effectGridXCoordinates[]; /* @source 0x80143FFC */
extern u8 effectGridYCoordinates[]; /* @source 0x80144000 */
extern u8 effectRowGridSamples[]; /* @source 0x80144004 */
extern u8 entryOriginXTable[];
extern u8 entryOriginYTable[];
extern u8 entryOriginZTable[];
extern u8 frontSelectionState[];
extern u8 D_80145E9B;
extern u16 recordPosXTable; /* @source 0x80145EBE */
extern u16 recordPosYTable; /* @source 0x80145EC0 */
extern u8 workRecordField79Table; /* @source 0x80145F09 */
extern u32 D_8014686C;
extern s32 scenarioBandBoundTable; /* @source 0x801468BC */
extern s32 D_801468C0;
extern s32 D_801468C4;
extern u8 D_80146874;
extern u8 D_80146875;
extern u16 frontStepCountdownState;
extern u8 D_80181B28[];
extern s16 D_801492DA;
extern s16 D_801492DC;
extern u8 g_ScenarioProgress;

u8 findFreeRecord(void);
void queueFrontendCue(u32 cue);
void setSharedFlagBit(u32 arg0, s32 arg1);
void func_801C601C(s32 arg0);
void func_801BFE34(s32 arg0, s32 arg1, s32 arg2);
void func_801BE1B0(s32 arg0);
void func_801C7A54(s32 arg0);
void releaseFrontendOverlay(void);
void seedMatchedCueRecords(void);

/* @source 0x801FB914
 * @behavior Overlay primary-state handler switching the shared sub-state byte
 * D_80146875 over thirteen cases. State 0 claims a table record through
 * findFreeRecord, publishes it at D_80145E9B and seeds its 0x74-byte row with
 * occupancy 1, selector 6, byte 6 = 1, cleared word 0x0C, the table byte
 * D_80181B28[workRecordField79Table] into word 0x10, recordPosXTable and recordPosYTable into
 * halfwords 0x2E and 0x30, then advances to 1. State 1, while the published
 * row's occupancy bit is clear, sets g_ScenarioProgress to 1, calls
 * func_801C601C(0) and advances to 2. State 2 at progress 2 calls
 * func_801BFE34(0x4A0000, 0x220000, 0x1E), func_801BE1B0(0)
 * and advances to 3. State 3 at progress 9 queues triggerFrontendSelectionCue(frontSelectionState,
 * 0x64, 8) and advances to 4. State 4 at progress 0x0A claims a record through
 * findFreeRecord published at scratchpad scratchpadTypeFlagsTable and seeds its row with
 * occupancy 1, selector 0x3B, word 0x34 = scenarioBandBoundTable, word 0x38 = D_801468C0
 * and word 0x3C = D_801468C4 + 0x01000000, arms frontStepCountdownState with 0x8C and
 * advances to 5. State 5 decrements frontStepCountdownState while it is non-zero, otherwise
 * claims a record at scratchpadTypeFlagsTable and seeds occupancy 1, selector 0x13, word 0x64
 * = -0x33E, word 0x68 = D_801492DA, word 0x6C = D_801492DC and byte 9 = 0xA0,
 * increments g_ScenarioProgress, queues queueFrontendCue(0x205) and advances to 6.
 * States 6 and 7 advance at progress 0x0C and 0x0D respectively, clearing
 * frontStepCountdownState in state 7. State 8 at progress 0x0E claims a row at scratchpadTypeFlagsTable
 * with occupancy 1, selector 0x13, word 0x64 = -0x2AA, words 0x68 and 0x6C =
 * D_801492DA and D_801492DC and byte 9 = 0x90 before advancing to 9; every
 * path of state 8 and the non-trigger path of state 9 then call
 * seedMatchedCueRecords and increment frontStepCountdownState. State 9 at progress 0x0F
 * queues activateFrontendSelection(0x5E, 0x64, 8), clears frontStepCountdownState and advances to 0x0A.
 * State 10 at progress 0x12 calls func_801C7A54(0x1E) and advances to 0x0B.
 * State 11 is empty; state 12 clears flag mode 3 through setSharedFlagBit,
 * releases with releaseFrontendOverlay and clears g_ScenarioProgress, D_80146874,
 * D_80146875. Its 0x18-byte frame keeps only $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSceneEventSwitch(void) {
  u8 index;
  u8* state_cell;
  u8* scratch_cell;

  switch (D_80146875) {
    case 0:
      index = findFreeRecord();
      state_cell = &D_80145E9B;
      *state_cell = index;
      if (index != 0xFF) {
        recordTable[(u32)(*state_cell) * 0x74u] = 1;
        frontEntryHandlerState[(u32)(*state_cell) * 0x74u] = 6;
        D_80143FCE[(u32)(*state_cell) * 0x74u] = 1;
        *(s32*)(frontEntryStepTable + (u32)(*state_cell) * 0x74u) = 0;
        *(s32*)(entryPositionYTable + (u32)(*state_cell) * 0x74u) =
            D_80181B28[workRecordField79Table];
        *(u16*)(D_80143FF6 + (u32)(*state_cell) * 0x74u) = recordPosXTable;
        *(u16*)(D_80143FF8 + (u32)(*state_cell) * 0x74u) = recordPosYTable;
        D_80146875 = 1;
      }
      break;

    case 1:
      if ((recordTable[(u32)D_80145E9B * 0x74u] & 1) == 0) {
        g_ScenarioProgress = 1;
        func_801C601C(0);
        D_80146875 = 2;
      }
      break;

    case 2:
      if (g_ScenarioProgress == 2) {
        func_801BFE34(0x4A0000, 0x220000, 0x1E);
        func_801BE1B0(0);
        D_80146875 = 3;
      }
      break;

    case 3:
      if (g_ScenarioProgress == 9) {
        triggerFrontendSelectionCue(frontSelectionState[0], 0x64, 8);
        D_80146875 = 4;
      }
      break;

    case 4:
      if (g_ScenarioProgress == 0xA) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;

        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x3B;
          *(s32*)(effectGridXCoordinates + (u32)(*scratch_cell) * 0x74u) = scenarioBandBoundTable;
          *(s32*)(effectGridYCoordinates + (u32)(*scratch_cell) * 0x74u) = D_801468C0;
          *(s32*)(effectRowGridSamples + (u32)(*scratch_cell) * 0x74u) =
              D_801468C4 + 0x01000000;
          frontStepCountdownState = 0x8C;
          D_80146875 = 5;
        }
      }
      break;

    case 5: {
      u16* timer = &frontStepCountdownState;
      if (*timer == 0) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;
        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = -0x33E;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = D_801492DC;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0xA0;
          {
            u8* progress_cell = &g_ScenarioProgress;
            (*progress_cell)++;
          }
          queueFrontendCue(0x205);
          D_80146875 = 6;
        }
      } else {
        *timer = *timer - 1;
      }
      break;
    }

    case 6:
      if (g_ScenarioProgress == 0xC) {
        D_80146875 = 7;
      }
      break;

    case 7:
      if (g_ScenarioProgress == 0xD) {
        frontStepCountdownState = 0;
        D_80146875 = 8;
      }
      break;

    case 8:
      if (g_ScenarioProgress == 0xE) {
        index = findFreeRecord();
        scratch_cell = &scratchpadTypeFlagsTable;

        *scratch_cell = index;
        if (index != 0xFF) {
          recordTable[(u32)index * 0x74u] = 1;
          frontEntryHandlerState[(u32)(*scratch_cell) * 0x74u] = 0x13;
          *(s32*)(entryOriginXTable + (u32)(*scratch_cell) * 0x74u) = -0x2AA;
          *(s32*)(entryOriginYTable + (u32)(*scratch_cell) * 0x74u) = D_801492DA;
          *(s32*)(entryOriginZTable + (u32)(*scratch_cell) * 0x74u) = D_801492DC;
          frontEntryValueTable[(u32)(*scratch_cell) * 0x74u] = 0x90;
          D_80146875 = 9;
        }
      }
      seedMatchedCueRecords();
      {
        u16* timer = &frontStepCountdownState;
        (*timer)++;
      }
      break;

    case 9:
      if (g_ScenarioProgress == 0xF) {
        activateFrontendSelection(0x5E, 0x64, 8);
        frontStepCountdownState = 0;
        D_80146875 = 0xA;
      } else {
        seedMatchedCueRecords();
        {
          u16* timer = &frontStepCountdownState;
          (*timer)++;
        }
      }
      break;

    case 10:
      if (g_ScenarioProgress == 0x12) {
        func_801C7A54(0x1E);
        D_80146875 = 0xB;
      }
      break;

    case 12:
      setSharedFlagBit(D_8014686C, 3);
      releaseFrontendOverlay();
      g_ScenarioProgress = 0;
      D_80146874 = 0;
      D_80146875 = 0;
      break;
  }
}
