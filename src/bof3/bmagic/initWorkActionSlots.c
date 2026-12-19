#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C, outside this payload. It
 * supplies byte 8 and the three words at 0x34, 0x38 and 0x3C copied into the
 * work object and the first claimed slot. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Flat field views of the 0x78-byte-stride action-slot store at 0x801EC330 in
 * the shared main executable. The original reaches each field through its own
 * symbol (lui $at,%hi(SYM), addu $at,$at,offset, store %lo(SYM)($at)) with the
 * scaled index shared by the stores of one group, so every addressed field
 * keeps its own address-anchored name. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 slotTargetXTable[]; /* @source 0x801EC364 @kind data */
extern u8 D_801EC368[]; /* @source 0x801EC368 @kind data */
extern u8 D_801EC36C[]; /* @source 0x801EC36C @kind data */
extern u8 D_801EC36E[]; /* @source 0x801EC36E @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared action-slot allocator and motion helper of the main executable. The
 * allocator returns the claimed slot index zero-extended, truncated to a byte
 * here without a failure test; the helper receives the selector 0x100. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* @source 0x801EEC94
 * @behavior Entry 0 of the six-word work byte 1 handler run at 0x801EEC04
 *           (0x801EEC94, 0x801EEE88, 0x801EEF38, 0x801EF048, 0x801EF080,
 *           0x801EF1C8), which the dispatcher dispatchWorkStep copies into its
 *           0x30-byte frame and invokes with the scratchpad work object's
 *           unsigned byte 1 scaled by four, so no jal in this payload names
 *           this address. It copies byte 8 and the words at 0x34, 0x38 and 0x3C
 *           of the shared battle record at 0x8014638C into the scratchpad work
 *           object at 0x1F800044, clears work byte 0xB, sets work byte 9 to
 *           0x10 and increments work byte 1 at byte width. It then claims one
 *           action slot through claimFreeActionSlot(1, 0x47), truncates the
 *           returned index to a byte and scales it by the 0x78-byte slot stride;
 *           that entry takes byte 0x01 = 0, byte 0x09 = 0, the scratch work
 *           pointer at word 0x74, and the work object's words 0x34 and 0x38 and
 *           halfword 0x3E at the matching slot fields, and work byte 0xB counts
 *           the claim. A loop then claims eight more slots the same way, each
 *           stamped with byte 0x01 = 1, byte 0x0B = (index & 3) * 8, byte 0x09 =
 *           ((u8)index >> 2) * 40 + 0x11, the published work pointer and the
 *           work object's words 0x34, 0x38 and 0x3C, incrementing work byte 0xB
 *           once per claim. It closes by invoking requestResourceSelector with selector
 *           0x100. Every store group re-reads the work pointer cell because a
 *           store through the loaded pointer may alias it. Takes no arguments,
 *           returns nothing and keeps a 0x18-byte frame holding $ra at 0x14 and
 *           $s0 at 0x10. The slot fields, the claim modes and the helper
 *           selectors stay address- and literal-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initWorkActionSlots(void) {
    u8 *record;
    u8 *work;
    u8 *slotWork;
    u8 count;
    u32 offset;

    record = battleSourceRecordState;
    g_battle_work[8] = record[8];
    work = g_battle_work;
    *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
    *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
    *(u32 *)(work + 0x3C) = *(u32 *)(record + 0x3C);
    work[0xB] = 0;
    g_battle_work[9] = 0x10;
    g_battle_work[1]++;
    {
        u32 firstOffset;
        u8 *firstSlotWork;
        u8 *firstWork;

        firstOffset = (u8)func_801E590C(1, 0x47) * 0x78;
        firstSlotWork = g_battle_work;
        D_801EC331[firstOffset] = 0;
        D_801EC339[firstOffset] = 0;
        firstWork = g_battle_work;
        *(u8 **)&actionSlotPointerTable[firstOffset] = firstSlotWork;
        *(u32 *)&slotTargetXTable[firstOffset] = *(u32 *)(firstWork + 0x34);
        *(u32 *)&D_801EC368[firstOffset] = *(u32 *)(firstWork + 0x38);
        *(u16 *)&D_801EC36E[firstOffset] = *(u16 *)(firstWork + 0x3E);
        firstWork[0xB]++;
    }
    count = 0;
    do {
        u32 loopOffset;
        u8 *loopSlotWork;
        u8 *loopWork;

        loopOffset = (u8)func_801E590C(1, 0x47) * 0x78;
        loopSlotWork = g_battle_work;
        D_801EC331[loopOffset] = 1;
        actionSlotSelectorTable[loopOffset] = (count & 3) << 3;
        D_801EC339[loopOffset] = ((count & 0xFF) >> 2) * 40 + 0x11;
        loopWork = g_battle_work;
        *(u8 **)&actionSlotPointerTable[loopOffset] = loopSlotWork;
        *(u32 *)&slotTargetXTable[loopOffset] = *(u32 *)(loopWork + 0x34);
        *(u32 *)&D_801EC368[loopOffset] = *(u32 *)(loopWork + 0x38);
        *(u32 *)&D_801EC36C[loopOffset] = *(u32 *)(loopWork + 0x3C);
        loopWork[0xB]++;
        count++;
    } while (count < 8);
    requestResourceSelector(0x100);
}
