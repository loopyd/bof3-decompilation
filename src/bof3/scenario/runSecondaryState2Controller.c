#include "bof3/scenario/scena16_internal.h"
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 @kind function */
void setFrontLocalMode(u16 local_mode); /* @source 0x8014ECAC @kind function */
void triggerFrontendSelectionCue(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161CD0 @kind function */

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

/* The 0x74-byte row at recordTable is seeded through one extern base per field
 * (frontEntryHandlerState/frontEntryValueTable and the word bases entryOriginXTable/entryOriginYTable/entryOriginZTable)
 * because the original re-materialises `lui at,0x8014` for every statement: a
 * single struct base lets the compiler fold the trailing stores into one
 * base+offset chain. Same spelling as the exact scena00 row seeders.
 */

/* @behavior Runs the secondary SCENA16 controller selected by the state byte
 * D_80146875 through a twelve-entry absolute jump table: state 0, while the gate
 * word frontModeGate is clear, runs setFrontLocalMode(1), func_8016C0C0(0, 0) and
 * activateFrontendSelection(6, 0x50, 8), raises flag 0x80 in the mode word D_80146258 and
 * advances; state 1 draws the 0x7A/0x64 window from D_80010020 over the shared
 * VRAM base and, while the gate word is clear, clears frontStepCountdownState and advances;
 * state 2 counts frontStepCountdownState up, runs func_8016C0C0(counter, counter),
 * re-draws that window and, at 0x7F, runs
 * setFrontLocalMode(0), clears the counter and advances; state 3 keeps re-drawing
 * that window while the gate word is set and otherwise arms effect bank 0x1F in
 * D_8014832E, runs startFrontendSession/func_8015C100/setFrontLocalMode(1), stores 1 in
 * D_80146867, clears frontStepCountdownState and advances; state 4 at D_80146867 = 0x54 runs
 * setFrontLocalMode(0) and advances; state 5, while the gate word is clear, clears
 * D_8014832E, runs setFrontLocalMode(1) and advances; state 6 draws the 0x50/0x50
 * window from D_80010022 and, while the gate word is clear, reloads 0x7F into
 * frontStepCountdownState and advances; state 7 re-draws that window, counts frontStepCountdownState down
 * and at zero runs setFrontLocalMode(0) and advances; state 8 draws the second window
 * while the gate word is set and otherwise seeds the front selector context
 * resolveFrontSelection(4, 0x440000, 0x80000, 5) before advancing; state 9, at
 * frontSideRouteState = 2, arms D_8014832E = 0x1F and advances; state 10, at
 * D_80146866 = 0x23, publishes findFreeRecord() in scratchpad 0x1F800000 and,
 * unless that byte is 0xFF, seeds the 0x74-byte row recordTable + index * 0x74
 * (+0 = 1, +5 = 0x13, the signed words D_801492D8 + 0x180, D_801492DA and
 * D_801492DC at +0x64/+0x68/+0x6C, +9 = 0x60) before advancing; state 11, at
 * D_80146867 = 0x60, seeds the front selector context
 * resolveFrontSelection(0x1F, 0x70000, 0x140000, 0), stores 0xFF in frontRequestKindState, runs
 * triggerFrontendSelectionCue(6, 0x50, 0x40), clears D_80146866 and D_80146875 and sets
 * D_80146874 to 3. States 0 through 10 advance D_80146875; states 0, 4, 5,
 * 8, 9 and 10 use its address. The row writes re-read the scratchpad index.
 * @source 0x801F7230
 * @status exact
 * @match 100.00
 * @residual none
 */
/* Keep each state's advancement pointer local to that state. */
void runSecondaryState2Controller(void) {
  switch (D_80146875) {
    case 0: {
      u8* next;
      u8  step;
      u16 flags;

      if (frontModeGate == 0u) {
        setFrontLocalMode(1u);
        func_8016C0C0(0, 0);
        activateFrontendSelection(6u, 0x50, 8);
        next = &D_80146875;
        step = *next;
        flags = D_80146258;
        step++;
        D_80146258 = flags | 0x80u;
        *next = step;
      }
      break;
    }

    case 1:
      SCENA16_DRAW_TEXT_OFFSET(0x7a, 100, D_80010020);
      if (frontModeGate == 0u) {
        frontStepCountdownState = 0u;
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;

    case 2: {
      u16* counter = (u16*)&frontStepCountdownState;

      *counter = (u16)(*counter + 1u);
      func_8016C0C0((s32)(s16)*counter, (s32)(s16)*counter);
      SCENA16_DRAW_TEXT_OFFSET(0x7a, 100, D_80010020);
      if (*counter == 0x7fu) {
        setFrontLocalMode(0u);
        *counter = 0u;
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;
    }

    case 3:
      if (frontModeGate != 0u) {
        SCENA16_DRAW_TEXT_OFFSET(0x7a, 100, D_80010020);
        break;
      }
      D_8014832E = 0x1fu;
      startFrontendSession();
      func_8015C100();
      setFrontLocalMode(1u);
      ((u8 *)&g_ScenarioProgress)[3] = 1u;
      frontStepCountdownState = 0u;
      D_80146875 = (u8)(D_80146875 + 1u);
      break;

    case 4: {
      u8* next;

      if (((u8 *)&g_ScenarioProgress)[3] == 0x54u) {
        setFrontLocalMode(0u);
        next = &D_80146875;
        *next = (u8)(*next + 1u);
      }
      break;
    }

    case 5: {
      u8* next;

      if (frontModeGate == 0u) {
        D_8014832E = 0u;
        setFrontLocalMode(1u);
        next = &D_80146875;
        *next = (u8)(*next + 1u);
      }
      break;
    }

    case 6:
      SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010022);
      if (frontModeGate == 0u) {
        frontStepCountdownState = 0x7fu;
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;

    case 7: {
      u16* counter = (u16*)&frontStepCountdownState;

      SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010022);
      *counter = (u16)(*counter - 1u);
      if (*counter == 0u) {
        setFrontLocalMode(0u);
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;
    }

    case 8: {
      u8* next;

      if (frontModeGate != 0u) {
        SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010022);
        break;
      }
      resolveFrontSelection(4u, 0x440000u, 0x80000u, 5u);
      next = &D_80146875;
      *next = (u8)(*next + 1u);
      break;
    }

    case 9: {
      u8* next;
      u8  step;

      if (frontSideRouteState == 2u) {
        next = &D_80146875;
        step = *next;
        D_8014832E = 0x1fu;
        *next = (u8)(step + 1u);
      }
      break;
    }

    case 10: {
      u8* next;
      u8* scratch;
      u8  object_index;

      if (((u8 *)&g_ScenarioProgress)[2] != 0x23u) {
        break;
      }

      object_index = findFreeRecord();
      scratch = &scratchpadTypeFlagsTable;
      *scratch = object_index;

      if (object_index != 0xffu) {
        recordTable[(u32)object_index * 0x74u] = 1u;
        frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13u;
        *(s32*)(entryOriginXTable + (u32)*scratch * 0x74u) =
            (s32)((s16)D_801492D8 + 0x180);
        *(s32*)(entryOriginYTable + (u32)*scratch * 0x74u) = (s32)(s16)D_801492DA;
        *(s32*)(entryOriginZTable + (u32)*scratch * 0x74u) = (s32)(s16)D_801492DC;
        frontEntryValueTable[(u32)*scratch * 0x74u] = 0x60u;
      }

      next = &D_80146875;
      *next = (u8)(*next + 1u);
      break;
    }

    case 11:
      if (((u8 *)&g_ScenarioProgress)[3] == 0x60u) {
        resolveFrontSelection(0x1fu, 0x70000u, 0x140000u, 0u);
        frontRequestKindState = 0xffu;
        triggerFrontendSelectionCue(6u, 0x50, 0x40);
        ((u8 *)&g_ScenarioProgress)[2] = 0u;
        D_80146874 = 3;
        D_80146875 = 0u;
      }
      break;
  }
}
