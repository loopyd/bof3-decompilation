#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell after each store
 * group because a store through the loaded pointer may alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle target byte at 0x80146384 in main executable RAM, outside this
 * overlay image and bound by this target's generated undefined-syms map. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Local battler count byte in main executable RAM, outside this overlay image
 * and bound by this target's generated undefined-syms map. The original
 * re-reads it on every loop test because the loop stores through pointers that
 * may alias it. */
extern u8 localBattlerCount; /* @source 0x801462F0 @kind unknown */

/* Action-slot pool in main executable RAM whose 0x78-byte stride the claimed
 * index scales. The original reaches every field through its own flat symbol
 * plus the scaled offset. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable action-slot allocator, outside this overlay image and
 * bound by this target's generated undefined-funcs map. It returns the claimed
 * index zero-extended; this body truncates the answer to a byte. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* @source 0x801EEEB0
 * @behavior Entry 1 (index 1, second word) of the thirteen-word code pointer
 *           run at 0x801EEC04 that dispatchWorkState copies into its own frame
 *           and calls through work byte 1 scaled by four, so no jal in the
 *           payload names this body. It increments work byte 9 at byte width
 *           and returns unless the stored byte is 16; at 16 it checks bit 0x80
 *           of the shared battle byte 0x80146384 and the local battler count
 *           at 0x801462F0. When both hold, it claims one action slot per
 *           battler through func_801E590C(1, 8), truncates the answer to a
 *           byte and scales it by the 0x78-byte slot stride (sll 4, subu,
 *           sll 3), then clears slot byte 0x01 at 0x801EC331, stores the
 *           battler ordinal in slot byte 0x04 at 0x801EC334, stores the
 *           running claim ordinal times 40 plus 1 in slot byte 0x09 at
 *           0x801EC339 and publishes the work pointer in slot word 0x74 at
 *           0x801EC3A4 while incrementing work byte 0xB once per claim. It
 *           re-reads the scratchpad pointer cell after each store group
 *           because a store through the loaded pointer may alias it. Finally
 *           it increments work byte 1, advancing to the next entry of the run.
 *           Takes no arguments and returns nothing; the 0x20-byte frame keeps
 *           $ra at 0x1C, $s1 at 0x14 and $s0 at 0x10. The roles of the slot
 *           field values and allocator arguments stay literal.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueBattlerActionSlots(void) {
    u8 i;
    u8 claimed;
    u8 slot;
    u32 slotOffset;
    u8 *published;
    u8 *record;

    claimed = 0;
    if (++g_battle_work[9] == 16) {
        if (D_80146384 & 0x80) {
            for (i = 0; i < localBattlerCount; i++) {
                slot = (u8)func_801E590C(1u, 8u);
                slotOffset = slot << 4;
                slotOffset -= slot;
                slotOffset <<= 3;
                published = g_battle_work;
                D_801EC331[slotOffset] = 0;
                D_801EC334[slotOffset] = i;
                D_801EC339[slotOffset] = claimed * 40 + 1;
                record = g_battle_work;
                *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
                record[0xB]++;
                claimed++;
            }
        }
        g_battle_work[1]++;
    }
}
