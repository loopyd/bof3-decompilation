#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateHelperReadyBoss, 0x800c1940);
WEAK_SYMBOL_AT(stateHelperReadyBoss2, 0x800c1adc);

/* Three groups of six branch destinations indexed by the low argument byte. */
WEAK_SYMBOL_AT(selectorCaseTargets, 0x800c1804);
WEAK_SYMBOL_AT(installFlag53Handlers, 0x800c1890);
WEAK_SYMBOL_AT(installFlag54Handlers, 0x800c1a2c);
WEAK_SYMBOL_AT(installFlag55Handlers, 0x800c1bc8);
WEAK_SYMBOL_AT(selectFlagStepData, 0x800c1cd8);
WEAK_SYMBOL_AT(configureFlagStepFields, 0x800c1dc4);
WEAK_SYMBOL_AT(selectMode27Branch, 0x800c2258);
WEAK_SYMBOL_AT(selectMode35Branch, 0x800c253c);
WEAK_SYMBOL_AT(selectMode41Branch, 0x800c2820);
WEAK_SYMBOL_AT(selectPairByParity, 0x800c20bc);
WEAK_SYMBOL_AT(stateStepDataTable, 0x800c2c38);
WEAK_SYMBOL_AT(battleSetupPhaseState, 0x80145fa8);
WEAK_SYMBOL_AT(battleActionModeState, 0x80146375);
