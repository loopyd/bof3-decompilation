#include "bof3/battle/battle03_internal.h"

extern int rand(void);

/* @behavior Chooses a random event from the pair for the current mode,
 * resolves its text handle and writes it to event slot zero.
 * @source 0x801DEAE0
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueModeDependentEvent(void) {
  u8  eventIds[6];
  u32 mode;
  u8* firstPair = eventIds;

  __builtin_memcpy(eventIds, modeEventIdsTable, sizeof(eventIds));
  mode = battleTurnCounterState;

  if (mode == 1) goto modeOne;
  if (mode && mode < 5) goto modesTwoToFour;
  goto otherModes;

modeOne:
  overwriteEventSlot(0u, 2u, 0u, 0u, 0xffu,
                     resolveTextHandle(firstPair[rand() & 1]));
  return;

modesTwoToFour:
  overwriteEventSlot(0u, 2u, 0u, 0u, 0xffu,
                     resolveTextHandle(eventIds[2 + (rand() & 1)]));
  return;

otherModes:
  overwriteEventSlot(0u, 2u, 0u, 0u, 0xffu,
                     resolveTextHandle(eventIds[4 + (rand() & 1)]));
}
