#include "bof3/bof3.h"

/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;
/* @source 0x80146874 @kind unknown */
extern u8 D_80146874;
/* @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;
/* @source 0x8014686C @kind unknown */
extern u32 D_8014686C;
/* @source 0x80146871 @kind unknown */
extern u8 sharedFrontFlagState;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x8018E244 @kind unknown */
extern u8 D_8018E244;
/* @source 0x80146254 @kind unknown */
extern u8 D_80146254;
/* @source 0x80144F5D @kind unknown */
extern u8 D_80144F5D[];
/* @source 0x80144F5E @kind unknown */
extern u8 D_80144F5E;
/* @source 0x80144F5F @kind unknown */
extern u8 D_80144F5F;
/* @source 0x80145E90 @kind unknown */
extern u8 partyWorkRecordTable[];
/* @source 0x80145F09 @kind unknown */
extern u8 workRecordField79Table[];
/* @source 0x801FE4E4 @kind unknown */
extern u8 D_801FE4E4;
/* @source 0x801FE4EC @kind unknown */
extern u8 D_801FE4EC[];

typedef struct {
  u32 words[0x50];
} ScenarioWorkRecord140;

void startFrontendAction(s32 arg0);
void setSharedFlagBit(u32 arg0, s32 arg1);
void releaseFrontendOverlay(void);
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void func_801C16B8(void);
void func_801C601C(u32 arg0);
void func_801C7A54(s32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u32 context_kind);

/* @source 0x801F9DF4
 * @behavior Word 8 (0-based) of the 18-word primary state table at
 *           0x801FE3E4, which dispatchPrimaryStateTable indexes with the
 *           shared primary scene state byte D_80146874. It steps the shared
 *           secondary scene state byte D_80146875 through a 42-entry case
 *           table, so every value of that byte at or above 0x2A falls to the
 *           epilogue, as do the unclaimed states 3, 6 to 9, 19, 23 to 29 and
 *           33 to 39 and 41. State 0 runs func_801C16B8 and func_801C601C
 *           mode 1, sorts the first three 0x140-byte local work records by
 *           their party byte at workRecordField79Table, copies D_80146254 entries of the
 *           selection bytes at D_80144F5D into D_801FE4EC, invalidates
 *           D_80144F5D to zero with 0xFF in D_80144F5E and D_80144F5F, sets
 *           D_80146254 to 1 and arms state 1 while publishing the previous
 *           count in D_801FE4E4. State 1 runs func_801BFE34 with 0x190000,
 *           0x410000 and 0x19 and arms state 2; state 2 runs func_801C7A54
 *           mode 0x19 and arms state 3. State 4 runs func_801C16B8, raises
 *           D_80146866 to 2, arms state 5 and runs resolveFrontSelection
 *           with 0x5C, 0x190000, 0x3C0000 and 0x85; state 5, at progress 4,
 *           runs releaseFrontendOverlay and clears scenarioWindowState to D_80146867 and both
 *           scene state bytes. State 10, unless D_80143BB0 already reads 2,
 *           runs func_801BE1B0 mode 6, func_801C601C mode 2 and arms state
 *           0x0B; state 11, at progress 2, runs func_801BFE34 with 0x190000,
 *           0x410000 and 0x1A and arms 0x0C; state 12, at progress 3, runs
 *           func_801C7A54 mode 0x1A and arms 0x0D. State 13, at progress 4,
 *           raises D_80146866 to 2, arms 0x0E and runs resolveFrontSelection
 *           with 0x5C, 0x190000, 0x3C0000 and 0x87. State 14, at progress
 *           0x0A, latches D_80143BB0 to 7, clears D_8018E244 to 1 and arms
 *           0x0F; state 15 arms 0x10 while D_80143BB0 reads zero; state 16
 *           queues action 0x23, latches the phase byte to 2 and arms 0x11;
 *           state 17, unless the phase byte reads 2, arms 0x12, runs
 *           func_801C16B8, toggles bit 0 of sharedFrontFlagState, hands D_8014686C
 *           and mode 0x1C to setSharedFlagBit and runs resolveFrontSelection
 *           with 0x57, 0x310000, 0x2D0000 and 4. States 18, 22, 32 and 41
 *           release the overlay through releaseFrontendOverlay and clear progress and
 *           the shared state bytes. State 20, unless D_80143BB0 already
 *           reads 2, latches it to 6 and arms 0x15; state 21 arms 0x16 while
 *           it reads zero; state 30, on the same test, latches it to 7,
 *           clears D_8018E244 and arms 0x1F; state 31 arms 0x20 while the
 *           phase byte reads zero; state 40, on the same test, arms 0x29,
 *           runs func_801C16B8, toggles bit 0 of sharedFrontFlagState and runs
 *           resolveFrontSelection with 0x57, 0x310000, 0x2D0000 and 4. The
 *           0x158-byte frame keeps $ra and the 0x140-byte swap temporary,
 *           and the 42-word case table sits in the overlay table data at
 *           0x801F6F1C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState8Phases(void) {
  switch (D_80146875) {
    case 0: {
      ScenarioWorkRecord140 temp;
      u8 i;
      u8 j;
      u8 oldCount;
      u32 offsetI;
      u32 offsetJ;

      func_801C16B8();
      func_801C601C(1u);
      for (i = 0; i < 2u; i++) {
        for (j = i + 1; j < 3u; j++) {
          offsetI = i * 0x140;
          offsetJ = j * 0x140;
          if (workRecordField79Table[offsetI] > workRecordField79Table[offsetJ]) {
            temp = *(ScenarioWorkRecord140 *)&partyWorkRecordTable[i * 0x140];
            *(ScenarioWorkRecord140 *)&partyWorkRecordTable[i * 0x140] =
                *(ScenarioWorkRecord140 *)&partyWorkRecordTable[j * 0x140];
            *(ScenarioWorkRecord140 *)&partyWorkRecordTable[j * 0x140] = temp;
          }
        }
      }
      i = 0;
      if (D_80146254 != 0u) {
        do {
          D_801FE4EC[i] = D_80144F5D[i];
          i++;
        } while (i < D_80146254);
      }
      oldCount = D_80146254;
      D_80144F5E = 0xFFu;
      D_80144F5F = 0xFFu;
      D_80144F5D[0] = 0u;
      D_80146254 = 1u;
      D_80146875 = 1u;
      D_801FE4E4 = oldCount;
      return;
    }

    case 1:
      func_801BFE34(0x190000u, 0x410000u, 0x19);
      D_80146875 = 2u;
      return;

    case 2:
      func_801C7A54(0x19);
      D_80146875 = 3u;
      return;

    case 4:
      func_801C16B8();
      D_80146866 = 2u;
      D_80146875 = 5u;
      resolveFrontSelection(0x5Cu, 0x190000u, 0x3C0000u, 0x85u);
      return;

    case 5:
      if (g_ScenarioProgress != 4u) {
        return;
      }

      releaseFrontendOverlay();
      scenarioWindowState = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 10:
      if (D_80143BB0 == 2u) {
        return;
      }

      func_801BE1B0(6u);
      func_801C601C(2u);
      D_80146875 = 0xBu;
      return;

    case 11:
      if (g_ScenarioProgress != 2u) {
        return;
      }

      func_801BFE34(0x190000u, 0x410000u, 0x1A);
      D_80146875 = 0xCu;
      return;

    case 12:
      if (g_ScenarioProgress != 3u) {
        return;
      }

      func_801C7A54(0x1A);
      D_80146875 = 0xDu;
      return;

    case 13:
      if (g_ScenarioProgress != 4u) {
        return;
      }

      D_80146866 = 2u;
      D_80146875 = 0xEu;
      resolveFrontSelection(0x5Cu, 0x190000u, 0x3C0000u, 0x87u);
      return;

    case 14:
      if (g_ScenarioProgress != 0xAu) {
        return;
      }

      D_80143BB0 = 7u;
      D_8018E244 = 1u;
      D_80146875 = 0xFu;
      return;

    case 15:
      if (D_80143BB0 != 0u) {
        return;
      }

      D_80146875 = 0x10u;
      return;

    case 16:
      startFrontendAction(0x23);
      D_80143BB0 = 2u;
      D_80146875 = 0x11u;
      return;

    case 17:
      if (D_80143BB0 == 2u) {
        return;
      }

      D_80146875 = 0x12u;
      func_801C16B8();
      sharedFrontFlagState ^= 1u;
      setSharedFlagBit(D_8014686C, 0x1C);
      resolveFrontSelection(0x57u, 0x310000u, 0x2D0000u, 4u);
      return;

    case 18:
      releaseFrontendOverlay();
      g_ScenarioProgress = 0u;
      scenarioWindowState = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 20: {
      u8 *phase;

      phase = &D_80143BB0;
      if (*phase == 2u) {
        return;
      }

      *phase = 6u;
      D_80146875 = 0x15u;
      return;
    }

    case 21:
      if (D_80143BB0 != 0u) {
        return;
      }

      D_80146875 = 0x16u;
      return;

    case 22:
      releaseFrontendOverlay();
      g_ScenarioProgress = 0u;
      scenarioWindowState = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 30: {
      u8 *phase;

      phase = &D_80143BB0;
      if (*phase == 2u) {
        return;
      }

      *phase = 7u;
      D_8018E244 = 0u;
      D_80146875 = 0x1Fu;
      return;
    }

    case 31:
      if (D_80143BB0 != 0u) {
        return;
      }

      D_80146875 = 0x20u;
      return;

    case 32:
      releaseFrontendOverlay();
      g_ScenarioProgress = 0u;
      scenarioWindowState = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 40:
      if (D_80143BB0 == 2u) {
        return;
      }

      D_80146875 = 0x29u;
      func_801C16B8();
      sharedFrontFlagState ^= 1u;
      resolveFrontSelection(0x57u, 0x310000u, 0x2D0000u, 4u);
      return;

    case 41:
      releaseFrontendOverlay();
      g_ScenarioProgress = 0u;
      scenarioWindowState = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    default:
      return;
  }
}
