#include "bof3/ui/game00_internal.h"

/* Stream slot starter of the shared EMI loader: records the stream index hint
 * byte and starts the content family's variant slot. */
extern void initFamilyStreamSlot(u32 slot_id, u32 mode); /* @source 0x8016728C */

/* @source 0x80197AA4
 * @behavior waits for the selected frontend route, configures its scenario
 * coordinates and stream mode, then advances the New Game/load preparation
 * chain.
 * @status exact
 * @match 100.00
 * @residual none
 * Note: the four multi-access objects (D_80146325, renderCellXState, renderCellYState,
 * frontPhaseIndexState) are reached through address-materialising locals because the
 * original materialises their addresses with lui/addiu and then uses
 * zero-displacement load/store pairs, which plain extern scalar access does not
 * emit. */
void stateFrontendRoutePrep(void) {
  u8 ready;
  u8 *flags;
  u16 *coord_x;
  u16 *coord_y;
  u16 *entry_serial;
  u16 serial_value;
  u32 step_y;
  u32 value;
  u32 base;

  ready = stateRoutesInitializeTint();
  updateWorkRecords();
  runFrameFinalizationServices();
  if (ready) {
    resetLayoutBank(1);
    flags = &D_80146325;
    if ((*flags & 1) == 0) {
      do {
        coord_x = &renderCellXState;
        *coord_x += frontRouteHorizontalTable[D_801462EC * 2];
      } while (0);
      step_y = (u8)frontRouteVerticalTable[D_801462EC * 2];
      do {
        value = D_801CD954;
        base = viewStepState;
        viewScaleState = 64;
        coord_y = &renderCellYState;
        value -= base;
        value = (s32)value >> 2;
        value = (s32)value >> 2;
        step_y <<= 12;
        step_y <<= 12;
        viewDeltaState = value;
      } while (0);
      {
        u16 current_y;

        current_y = *coord_y;
        *coord_y = current_y + ((s32)step_y >> 24);
      }
    }
    if ((*flags & 0x10) == 0) {
      if ((D_801462EC & 2) != 0) {
        initFamilyStreamSlot(D_80145024 & 0x7f, 2);
      } else {
        initFamilyStreamSlot(D_80145024 & 0x7f, 1);
      }
    }
    do {
      entry_serial = &frontPhaseIndexState;
      serial_value = *entry_serial;
    } while (0);
    orderTableIndexState = 4;
    D_80149333 = 2;
    {
      u8 route;

      do {
        route = D_801462EC;
        serial_value += 1;
        frontRouteParityState = route & 1;
      } while (0);
      *entry_serial = serial_value;
    }
  }
}
