#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell of the overlay run. Spelled as the named
 * fixed address rather than through the constant-address accessor, because the
 * original re-emits `lui $vN,0x1F80` plus the folded `lw $vN,68($vN)` before
 * every access group. The `D_<ADDRESS>` spelling binds with no map row.
 * @source 0x1F800044 @kind unknown
 */
extern u8* D_1F800044;

/* In-payload handler of this target at 0x801F390C, word 1 of the shorter
 * handler run based at 0x801F4DCC and word 3 of the run at 0x801F4DC4. This
 * body advances the record through it once before selecting handler index 1,
 * which is this same routine. */
void stepTintRearmCeiling(void);

/* @source 0x801F387C
 * @behavior Handler index 0 of the shorter work-record state-byte-4 handler
 *           run based at 0x801F4DCC and word 2 of the run based at 0x801F4DC4,
 *           so the body has no `jal` caller. It sets flag bit 0x20 of byte 0 of
 *           the scratchpad work record published through the pointer cell
 *           0x1F800044, then, after a fresh cell load, clears flag bit 0x40.
 *           With a third cell load it writes 1 into the 0x5C marker byte, and
 *           with a fourth it writes -0x80 into the signed level bytes 0x5F,
 *           0x5E and 0x5D in that order. It then calls stepTintRearmCeiling and,
 *           after a fifth fresh cell load, writes 1 into the dispatch byte at
 *           offset 0x04, so the following frame steps the record through
 *           handler index 1 of that run instead of this arming entry. Takes no
 *           arguments and returns nothing; its 0x18-byte frame keeps ra and
 *           s0, which holds the 1 that both byte stores write, and the first
 *           record-pointer load precedes the frame creation.
 *
 * Naming evidence: 0x801448EC is not touched here; the record is the scratchpad
 *   work record at pointer cell 0x1F800044, whose signed channel bytes 0x5D to
 *   0x5F this target's exact lifts at 0x801F3740 and 0x801F390C name as the
 *   tint channels, and 0x801F4DCC is the shortened state-byte-4 run the
 *   dispatcher callStateStepTable3 indexes. Byte 0x5C is the record mode byte
 *   and byte 0x04 the handler index of the state-byte-4 dispatcher of this
 *   overlay, so this body arms the tint level triple at -0x80 and hands the
 *   record to the ceiling step.
 *
 * Shape evidence: the body is byte-identical to the exact lift armWorkLevelTriple
 *   at 0x801F4760 of target emi/world04/area172/13 except for its one `jal`
 *   word, which names that target's own 0x801F47F0 advance handler in place of
 *   this target's 0x801F390C stepTintRearmCeiling. The arm at 0x801F4790 of that
 *   payload matches every instruction word with all immediates masked, and both
 *   bodies run the same five cell loads, the same flag and level stores and the
 *   same handler-index store. One payload scan over out/binaries found these
 *   144 bytes at offset 0xC7C in this payload alone, so no byte-identical twin
 *   exists to clone.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armTintLevelTriple(
    void) {
  u8* levels;

  D_1F800044[0] |= 0x20;
  D_1F800044[0] &= 0xbf;
  D_1F800044[0x5c] = 1;
  levels = D_1F800044;
  *(s8*)(levels + 0x5f) = -0x80;
  *(s8*)(levels + 0x5e) = -0x80;
  *(s8*)(levels + 0x5d) = -0x80;
  stepTintRearmCeiling();
  D_1F800044[4] = 1;
}
