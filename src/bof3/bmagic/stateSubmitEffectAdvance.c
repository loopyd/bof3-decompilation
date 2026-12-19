#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell for the byte-9 ramp
 * before the frame is created and again for the byte-2 increment after the
 * helper calls, because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C, outside this overlay image.
 * This target's generated undefined_syms_auto.txt already binds the address.
 * The original materialises the cell address once in a saved register across
 * the first helper call and reads the pointer through it before each call. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Shared battle target byte at 0x80146384, outside this overlay image and bound
 * by the generated undefined_syms_auto.txt row; the original reads it with a
 * single lbu and forwards it to helper 0x800A9820. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared main-executable helpers: 0x80196718 submits the record it is handed,
 * 0x8019651C submits a positional effect for that record and returns its effect
 * byte (unused here), and 0x800A9820 forwards the unsigned battle byte. All
 * three sit outside this payload and are backed by this target's generated
 * undefined_funcs_auto.txt rows. */
extern void submitBattleRecord(void *arg0); /* @source 0x80196718 @kind function */
extern s32 submitPositionEffect(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* @source 0x8019651C @kind function */
extern void markBattlerTargetReady(u8 arg0); /* @source 0x800A9820 @kind function */

/* @source 0x801EF078
 * @behavior Work-byte-1 handler entry 2 of the fifteen-entry handler-pointer
 *           run based at 0x801F04D0: the word at 0x801F04D8 is the only word in
 *           this payload that holds this address, so no jal names this body and
 *           the table row proves the entry boundary and the no-argument ABI. It
 *           adds two to work-object byte 9 modulo 256 through the pointer cell
 *           at 0x1F800044 (lbu / addiu 2 / sb) and tests the stored byte
 *           truncated to eight bits (andi 0xFF) against 0x10, leaving through
 *           the shared epilogue while it differs. Only on equality it
 *           materialises the pointer cell at 0x8014638C once in a saved
 *           register, reloads the record pointer through it and calls the
 *           shared helper at 0x80196718, reloads that pointer through the same
 *           saved base and calls the shared helper at 0x8019651C with offsets
 *           -8, -8, -8 and mode 1 (its fifth argument stored at $sp+0x10 in the
 *           call delay slot), forwards the unsigned battle byte at 0x80146384
 *           to the helper at 0x800A9820, then re-reads the work pointer cell and
 *           increments work-object byte 2 modulo 256. Takes no arguments,
 *           returns nothing and keeps a 0x20-byte frame holding $ra at 0x1C and
 *           $s0 at 0x18. Helper roles beyond these observed calls and record
 *           fields stay address-anchored. The fifth-argument call shape and
 *           helper prototypes follow the exact sibling workSubmitSelectedRaise
 *           of emi/bmagic/magic098/03 (0x801EF1B4), while the stored-byte test
 *           against 0x10 and the single conditional arm come from this span's
 *           own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSubmitEffectAdvance(void) {
  if ((g_battle_work[9] += 2) == 0x10) {
    u8 **cell = &battleSourceRecordState;

    submitBattleRecord(*cell);
    submitPositionEffect(*cell, -8, -8, -8, 1);
    markBattlerTargetReady(D_80146384);
    g_battle_work[2]++;
  }
}
