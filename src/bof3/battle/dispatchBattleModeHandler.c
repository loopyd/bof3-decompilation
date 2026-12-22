#include "bof3/battle/battle03_internal.h"

typedef struct Battle03EntryHandlerTable {
  Battle03Handler entries[6];
} Battle03EntryHandlerTable;

extern Battle03EntryHandlerTable battleEntryHandlerTable; /* @source 0x801D0C04 @kind table */
extern void (*enemyHandlerModeCallback)(); /* @source 0x801463AC @kind data */

/* @source 0x801D112C
 * @behavior Copies the six-entry battleEntryHandlerTable into a local stack
 * handler array, optionally invokes enemyHandlerModeCallback with argument
 * value 3 in a0 when enemyHandlerMode and D_801462E0 are both non-zero
 * (return value ignored; this describes the observed argument value 3 in a0
 * only, not a uniform callback width or prototype), then dispatches through
 * the local array indexed by D_801462E0 without a bounds guard. No arguments;
 * void return.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchBattleModeHandler(void) {
  Battle03EntryHandlerTable handlers;

  handlers = battleEntryHandlerTable;
  if (enemyHandlerMode != 0 && D_801462E0 != 0) {
    enemyHandlerModeCallback(3);
  }
  handlers.entries[D_801462E0]();
}
