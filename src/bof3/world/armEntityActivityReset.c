#include "bof3/world/area00813_internal.h"

extern void selectActiveWorkSequence(u32 flag);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F39BC
 * @behavior raises bit 0x40 in the activity flags of the work-area entity
 *           selected by the scratch state entity index, installs that entity
 *           as the scratch work pointer, requests the shared area resource
 *           selector with argument 1, restores the previous scratch work
 *           pointer and finally calls the shared 0x80196070 work-area reset
 *           helper.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armEntityActivityReset(void) {
  World00Area008State* state;
  World00Area008State* previous;
  World00Area008State* work;
  u8 entityIndex;

  state = g_areaWork;
  entityIndex = state->entityIndex;
  previous = (World00Area008State*)&workRecordTable[entityIndex];
  /* The selected work-area entity is the record the mode handlers install
   * as the scratch state, so its activity flag is byte 0 of that record. */
  ((World00Area008Entity*)previous)->flags |= 0x40;
  previous = g_areaWork;
  work = (World00Area008State*)&workRecordTable[previous->entityIndex];
  g_areaWork = work;
  selectActiveWorkSequence(1);
  g_areaWork = previous;
  stateClearWorkHead();
}
