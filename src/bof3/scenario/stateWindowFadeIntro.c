#include "bof3/scenario/scena16_internal.h"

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
 * D_80146875 through a ten-entry absolute jump table: state 0, while the gate
 * word frontModeGate is clear, runs setFrontLocalMode(1) and advances; state 1 draws
 * the 0x50/0x50 window from D_80010004 over the shared VRAM base and, while the
 * gate word is clear, reloads 0x7F into frontStepCountdownState and advances; state 2
 * re-draws that window, counts frontStepCountdownState down and at zero runs
 * setFrontLocalMode(0) before advancing; state 3 keeps re-drawing that window while
 * the gate word is set and otherwise runs setFrontLocalMode(1), stores 0x30 in
 * D_80146866, arms effect bank 0x1F in D_8014832E, publishes findFreeRecord() in
 * scratchpad 0x1F800000 and, unless that byte is 0xFF, seeds the 0x74-byte row
 * recordTable + index * 0x74 (+0 = 1, +5 = 0x13, the signed words D_801492D8 +
 * 0x1C0, D_801492DA and D_801492DC at +0x64/+0x68/+0x6C, +9 = 0xFF) before
 * advancing; state 4, while the gate word is clear, clears frontStepCountdownState and
 * advances; state 5 draws the 0x48/0x50 window from D_80010006, counts
 * frontStepCountdownState up and, at 0x20, copies the palette block, reloads 0x7F and
 * advances; at other values it clamps the palette channels with the count.
 * State 6 re-draws that window, counts frontStepCountdownState down and at zero
 * reloads 0x20 and advances; state 7 counts frontStepCountdownState down and, above zero,
 * re-draws that window and clamps the palette channels with the fresh count,
 * otherwise copies the palette block, reloads 0x1E and advances; state 8 counts
 * frontStepCountdownState down and advances at zero; state 9 runs activateFrontendSelection(2, 100,
 * 0x20), seeds the front selector context resolveFrontSelection(2, 0x340000, 0x430000,
 * 3), requests secondary state 4 in D_80146874 and returns the state byte to 0.
 * The advancing states either increment D_80146875 through its address or
 * through one %hi/%lo store, and the 0x74-byte row writes re-read the index
 * byte from scratchpad.
 * @source 0x801F7790
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateWindowFadeIntro(void) {
  u8* next;

  switch (D_80146875) {
    case 0:
      if (frontModeGate != 0u) {
        break;
      }

      setFrontLocalMode(1u);
      next = &D_80146875;
      *next = (u8)(*next + 1u);
      break;

    case 1:
      SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010004);
      if (frontModeGate == 0u) {
        frontStepCountdownState = 0x7fu;
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;

    case 2: {
      u16* timer;

      SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010004);
      timer = &frontStepCountdownState;
      *timer = (u16)(*timer - 1u);
      if (*timer == 0u) {
        setFrontLocalMode(0u);
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;
    }

    case 3:
      if (frontModeGate != 0u) {
        SCENA16_DRAW_TEXT_OFFSET(0x50, 0x50, D_80010004);
        break;
      }

      setFrontLocalMode(1u);
      ((u8 *)&g_ScenarioProgress)[2] = 0x30u;
      D_8014832E = 0x1fu;

      {
        u8* scratch;
        u8  object_index;

        object_index = findFreeRecord();
        scratch = &scratchpadTypeFlagsTable;
        *scratch = object_index;

        if (object_index != 0xffu) {
          recordTable[(u32)object_index * 0x74u] = 1u;
          frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13u;
          *(s32*)(entryOriginXTable + (u32)*scratch * 0x74u) =
              (s32)((s16)D_801492D8 + 0x1c0);
          *(s32*)(entryOriginYTable + (u32)*scratch * 0x74u) = (s32)(s16)D_801492DA;
          *(s32*)(entryOriginZTable + (u32)*scratch * 0x74u) = (s32)(s16)D_801492DC;
          frontEntryValueTable[(u32)*scratch * 0x74u] = 0xffu;
        }
      }

      next = &D_80146875;
      *next = (u8)(*next + 1u);
      break;

    case 4:
      if (frontModeGate != 0u) {
        break;
      }

      frontStepCountdownState = 0u;
      D_80146875 = (u8)(D_80146875 + 1u);
      break;

    case 5: {
      u16* timer;
      u16  count;

      SCENA16_DRAW_TEXT_OFFSET(0x48, 0x50, D_80010006);
      timer = &frontStepCountdownState;
      count = (u16)(*timer + 1u);
      *timer = count;
      if (count == 0x20u) {
        copyPaletteSerial();
        *timer = 0x7fu;
        D_80146875 = (u8)(D_80146875 + 1u);
      } else {
        mathPaletteChannels((u32)((u8)count));
      }
      break;
    }

    case 6: {
      u16* timer;

      SCENA16_DRAW_TEXT_OFFSET(0x48, 0x50, D_80010006);
      timer = &frontStepCountdownState;
      *timer = (u16)(*timer - 1u);
      if (*timer == 0u) {
        *timer = 0x20u;
        D_80146875 = (u8)(D_80146875 + 1u);
      }
      break;
    }

    case 7: {
      u16* timer;

      timer = &frontStepCountdownState;
      *timer = (u16)(*timer - 1u);
      if (*timer != 0u) {
        SCENA16_DRAW_TEXT_OFFSET(0x48, 0x50, D_80010006);
        mathPaletteChannels((u32)((u8)*timer));
        break;
      }
      copyPaletteSerial();
      *timer = 0x1eu;
      D_80146875 = (u8)(D_80146875 + 1u);
      break;
    }

    case 8: {
      u16* timer;

      timer = &frontStepCountdownState;
      *timer = (u16)(*timer - 1u);
      if (*timer != 0u) {
        break;
      }

      D_80146875 = (u8)(D_80146875 + 1u);
      break;
    }

    case 9:
      activateFrontendSelection(2u, 100, 0x20);
      resolveFrontSelection(2u, 0x340000u, 0x430000u, 3u);
      D_80146874 = 4;
      D_80146875 = 0u;
      break;
  }

  if (renderScrollYState == 0x4400u) {
    s32* word0;
    s32* word1;
    s32* word2;

    renderScrollYState = 0x6200u;
    word0 = &D_8014930C;
    word1 = &D_80147A90;
    word2 = &D_80143F80;
    cellRefYState = (u16)(cellRefYState - 0x1eu);
    *word0 += -0x1e0000;
    *word1 += -0x1e0000;
    *word2 += -0x1e0000;
    func_80154698();
  }
}
