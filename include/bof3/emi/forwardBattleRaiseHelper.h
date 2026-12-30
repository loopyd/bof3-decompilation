#ifndef BOF3_EMI_FORWARD_BATTLE_RAISE_HELPER_H
#define BOF3_EMI_FORWARD_BATTLE_RAISE_HELPER_H

#include "bof3/bof3.h"

/* EMI overlay forward-battle raise helpers.
 *
 * Nine overlays carry the same 18-instruction, 72-byte whole-function body
 * (assembly_block:49f35d0282f35733): read the shared battle target byte at
 * 0x80146384 with an unsigned byte load, pass its zero-extended value to the
 * shared helper markBattlerTargetReady, raise bit 0x4 of the shared battle
 * global halfword at 0x801462E8, then invoke the shared helper
 * clearQueuedSlotState. The emitted symbol name and the target binding of the
 * byte cell differ per overlay; the shape does not. This macro is the single
 * definition the family uses.
 *
 * Put each emitted function's metadata block directly above its standalone
 * invocation; the metadata checker attributes one function per invocation.
 *
 *     /* @source 0x801EEF58 ... *\/
 *     EMI_DEFINE_FORWARD_BATTLE_RAISE_HELPER(forwardBattleRaiseHelper, battleTargetCode);
 */

void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 */
void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* Shared battle global halfword at 0x801462E8. Every member of the family
 * binds the same word through its own symbols.txt; it lives in the main
 * executable, outside each overlay. */
extern volatile u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* Emit one copy of the shape. `name` is the emitted function; `targetByte`
 * names the target's binding of the shared battle byte at 0x80146384 that the
 * original loads and passes to markBattlerTargetReady. Each owning target
 * declares that cell next to its invocation under the spelling its own
 * symbols.txt binds (battleTargetCode where the target map carries the name,
 * the generated D_80146384 address binding otherwise). */
#define EMI_DEFINE_FORWARD_BATTLE_RAISE_HELPER(name, targetByte)              \
  void name(void) {                                                          \
    markBattlerTargetReady(targetByte);                                      \
    battleFlagsState |= 4;                                                   \
    clearQueuedSlotState();                                                  \
  }

#endif /* BOF3_EMI_FORWARD_BATTLE_RAISE_HELPER_H */