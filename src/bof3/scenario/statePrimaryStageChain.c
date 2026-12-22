#include "bof3/scenario/scena00_internal.h"
void triggerFrontendSelectionCue(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161CD0 @kind function */

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

/* @behavior Runs the primary SCENA00 state controller selected by the state byte
 * D_80146875: state 0 clears the tick word frontStepCountdownState and raises flag 0x80 in the
 * mode word D_80146258 when the gate word frontModeGate is clear; state 1 ticks
 * frontStepCountdownState up to 0x7C before arming effect bank 0x1F in D_8014832E,
 * D_80146867 = 1 and state 2; state 2 advances to state 3 when D_80146867 reads
 * 0x54; state 3 clears D_8014832E and requests primary mode 2 in D_80143BB0;
 * state 4 seeds the front selector context (4, 0x440000, 0x80000, 5); state 5
 * sets D_8014832E = 0x1F and advances to state 6; state 6, when the shared mode
 * byte D_80146866 reads 0x23, stores the object byte findFreeRecord() in
 * scratchpad 0x1F800000 and seeds that object's 0x74-byte row at 0x80143FC8
 * (+0 = 1, +5 = 0x13, +9 = 0x60 and the s16 words D_801492D8 + 0x180,
 * D_801492DA, D_801492DC at +0x64/+0x68/+0x6C) unless the byte is 0xFF; state 7,
 * when D_80146867 reads 0x60, seeds the front selector context
 * (0x1F, 0x70000, 0x140000, 0) and requests primary state 3 by storing
 * D_80146874 = 3 and D_80146875 = 0.
 * @source 0x801F9BE4
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimaryStageChain(void) {
  switch (D_80146875) {
    case 0:
      if (frontModeGate != 0u) {
        break;
      }

      func_8016C0C0(0, 0);
      startFrontendAction(0x10u);
      D_80143BB0 = 2u;
      activateFrontendSelection(6u, 0x5a, 8);
      frontStepCountdownState = 0u;
      D_80146875 = 1u;
      D_80146258 |= 0x80u;
      break;

    case 1: {
      u16* counter = (u16*)&frontStepCountdownState;

      func_8016C0C0((s32)(s16)*counter, (s32)(s16)*counter);
      if (*counter < 0x7cu) {
        *counter = (u16)(*counter + 1u);
      }

      if (D_80143BB0 == 2u) {
        break;
      }

      func_8016C0C0(0x7f, 0x7f);
      D_8014832E = 0x1fu;
      startFrontendSession();
      func_8015C100();
      setFrontLocalMode(1u);
      D_80146867 = 1u;
      *counter = 0u;
      D_80146875 = 2u;
      break;
    }

    case 2:
      if (D_80146867 == 0x54u) {
        setFrontLocalMode(0u);
        D_80146875 = 3u;
      }
      break;

    case 3:
      if (frontModeGate == 0u) {
        D_8014832E = 0u;
        startFrontendAction(0x11u);
        D_80143BB0 = 2u;
        D_80146875 = 4u;
      }
      break;

    case 4:
      if (D_80143BB0 == 2u) {
        break;
      }

      resolveFrontSelection(4u, 0x440000u, 0x80000u, 5u);
      D_80146875 = 5u;
      break;

    case 5:
      if (frontSideRouteState == 2u) {
        D_8014832E = 0x1fu;
        D_80146875 = 6u;
      }
      break;

    case 6: {
      u8* scratch;
      u8  object_index;

      if (D_80146866 != 0x23u) {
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

      D_80146875 = 7u;
      break;
    }

    case 7:
      if (D_80146867 == 0x60u) {
        resolveFrontSelection(0x1fu, 0x70000u, 0x140000u, 0u);
        frontRequestKindState = 0xffu;
        triggerFrontendSelectionCue(6u, 0x5a, 0x40);
        D_80146874 = 3u;
        D_80146875 = 0u;
      }
      break;
  }
}
