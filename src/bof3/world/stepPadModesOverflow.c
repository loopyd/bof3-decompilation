#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DB140
 * @behavior AREA030 work-record dispatch step, handler 2 of the local table
 * 0x801E2268 selected by scratch work-record byte 3: saves the selected-record
 * value byte selectedValueState into savedSelectionValueState. While the shared counter effectGridYCoordinates
 * reads at most 0x3E7FFF it walks the two pad halfwords: pad bits 0xC000 of
 * D_80145AA4 select record value 2 with the fresh countdown 8 in scratch byte 9
 * and the byte at 0x801E320C + 5 published into transitionStatusState, otherwise the
 * existing countdown is decremented and serviced by advanceFrontWorkSequence or, once it
 * reads zero, record value 0 with the 0 request 7 is restored; pad bits 0x3000
 * clear record value and the signed record cell at 0x801468A4 while sliding
 * 0x801E320C + 6 in with request 0; pad bit 0x40 selects record value 1 with
 * 0x801E320C + 4 and request 7. Both 0x40 arms step the signed record cell down
 * by (0x801E320C + 3) + 2 and run selectRecordValueSlot, the second one
 * through stateValueFrameMask. Local paths issue zero, one or two increments
 * or one decrement of the progress byte. Above that counter limit it resets the shared selection counter
 * D_80144199 to 1, the state bytes selectionPhaseState and frontendStepState to 4, the mode byte
 * to 7, clears entryStateTable and D_8014420D, sets handler 6 on the active record,
 * plays cue 0x203, restarts the frontend effect, queues cue (0x2A, 100, 8),
 * selects 0xA, advances scratch byte 3 to 3 and returns; every other path ends
 * with audioCueChangedValue.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepPadModesOverflow(void) {
  u8* work;

  savedSelectionValueState = selectedValueState;
  if (effectGridYCoordinates > 0x3E7FFF) {
    selectionCount = 1;
    selectionPhaseState = 4;
    frontendStepState = 4;
    selectionMode = 7;
    entryStateTable = 0;
    D_8014420D = 0;
    workRecordTable[activeRecordIndexState].handler_01 = 6;
    queueFrontendCue(0x203);
    func_8015D404(0, 1);
    activateFrontendSelection(0x2A, 100, 8);
    func_8014D8D4(0xA);
    work = scratchpadWorkPointer;
    work[3] = 3;
    return;
  }
  if (D_80145AA4 & 0xC000) {
    if (GAME_FRONT_PAD_STATE & 0xC000) {
      u8 selection;
      do {
        selection = 2;
      } while (0);
      work = scratchpadWorkPointer;
      selectedValueState = selection;
      work[9] = 8;
      transitionStatusState = setupFrontScriptHooks[5];
      func_8014D8D4(8);
      selectionProgress++;
    } else {
      work = scratchpadWorkPointer;
      if (work[9] != 0) {
        work[9] = work[9] - 1;
        advanceFrontWorkSequence();
        selectionProgress++;
      } else {
        transitionStatusState = 0;
        selectedValueState = 0;
        func_8014D8D4(7);
      }
    }
    if (GAME_FRONT_PAD_STATE & 0x40) {
      workRecordTable[activeRecordIndexState].unk_1C =
          (s8)(workRecordTable[activeRecordIndexState].unk_1C - (((u8*)setupFrontScriptHooks)[3] + 2));
      func_8014D8D4(7);
      selectRecordValueSlot();
      recordSelectionProgressState[0]++;
    } else if (D_80145AA4 & 0x40) {
      stateValueFrameMask();
      selectRecordValueSlot();
      advanceFrontWorkSequence();
      recordSelectionProgressState[0]++;
    }
  } else if (D_80145AA4 & 0x3000) {
    s8* mode;
    u32 selected;
    mode = setupFrontScriptHooks;
    selected = activeRecordIndexState;
    selectedValueState = 0;
    do {
      transitionStatusState = mode[6];
    } while (0);
    workRecordTable[selected].unk_1C = 0;
    func_8014D8D4(0);
    selectionProgress--;
  } else if (D_80145AA4 & 0x40) {
    if (GAME_FRONT_PAD_STATE & 0x40) {
      workRecordTable[activeRecordIndexState].unk_1C =
          (s8)(workRecordTable[activeRecordIndexState].unk_1C - (((u8*)setupFrontScriptHooks)[3] + 2));
    } else {
      stateValueFrameMask();
    }
    selectedValueState = 1;
    transitionStatusState = setupFrontScriptHooks[4];
    func_8014D8D4(7);
    advanceFrontWorkSequence();
    selectionProgress++;
  } else {
    selectedValueState = 0;
    transitionStatusState = 0;
    workRecordTable[activeRecordIndexState].unk_1C = 0;
    func_8014D8D4(7);
  }
  audioCueChangedValue();
}
