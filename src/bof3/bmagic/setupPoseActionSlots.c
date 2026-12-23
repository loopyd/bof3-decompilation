#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC333[]; /* @source 0x801EC333 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern void submitBattleRecord(void *record); /* @source 0x80196718 */
extern s32 submitPositionEffect(void *record, s32 x, s32 y, s32 z, s32 mode); /* @source 0x8019651C */
extern u32 claimFreeActionSlot(u32 kind, u32 mode); /* @source 0x801E590C */
extern void requestResourceSelector(u16 value); /* @source 0x8015D71C */

/* @source 0x801EEC88
 * @behavior First entry of the five-word handler run at 0x801EEC04, selected
 *           by work byte 1. Copy byte 8 and position words 0x34/0x38/0x3C
 *           from the record in 0x8014638C to the scratchpad work object.
 *           Submit that record to 0x80196718 and 0x8019651C with arguments
 *           0/0/0/1, storing the latter result in work byte A. Claim nine
 *           action slots through 0x801E590C(1, 12), each of stride 0x78:
 *           the first clears byte 1, the next four set byte 1 to 1, byte 3
 *           to ordinal 0..3 and byte B to ordinal times four, and the last
 *           four set byte 1 to 2 and byte 3 to ordinal 0..3. Each slot gets
 *           the current work pointer at word 0x74. Invoke 0x8015D71C(0x100),
 *           set work byte 9 to 8, clear byte B and advance byte 1. The
 *           helper roles and slot-field meanings remain address/offset anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupPoseActionSlots(void) {
    u8 *record;
    u8 *work;
    u8 *first;
    u8 *band1;
    u8 *band2;
    u32 slot;
    u32 firstOffset;
    u32 band1Offset;
    u32 band2Offset;
    u32 i;

    record = battleSourceRecordState;
    g_battle_work[8] = record[8];
    work = g_battle_work;
    ((u32 *)work)[0xD] = ((u32 *)record)[0xD];
    ((u32 *)work)[0xE] = ((u32 *)record)[0xE];
    ((u32 *)work)[0xF] = ((u32 *)record)[0xF];
    submitBattleRecord(record);
    g_battle_work[0xA] = submitPositionEffect(record, 0, 0, 0, 1);
    slot = claimFreeActionSlot(1, 12) & 0xff;
    firstOffset = slot * 0x78;
    first = g_battle_work;
    D_801EC331[firstOffset] = 0;
    *(u8 **)(actionSlotPointerTable + firstOffset) = first;
    for (i = 0; i < 4u; i++) {
        slot = claimFreeActionSlot(1, 12) & 0xff;
        band1Offset = slot * 0x78;
        band1 = g_battle_work;
        D_801EC333[band1Offset] = i;
        D_801EC331[band1Offset] = 1;
        actionSlotSelectorTable[band1Offset] = i * 4;
        *(u8 **)(actionSlotPointerTable + band1Offset) = band1;
    }
    for (i = 0; i < 4u; i++) {
        slot = claimFreeActionSlot(1, 12) & 0xff;
        band2Offset = slot * 0x78;
        band2 = g_battle_work;
        D_801EC333[band2Offset] = i;
        D_801EC331[band2Offset] = 2;
        *(u8 **)(actionSlotPointerTable + band2Offset) = band2;
    }
    requestResourceSelector(0x100);
    g_battle_work[9] = 8;
    g_battle_work[0xB] = 0;
    g_battle_work[1]++;
}
