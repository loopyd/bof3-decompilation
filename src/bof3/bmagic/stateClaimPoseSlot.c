#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC338[]; /* @source 0x801EC338 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 D_801EC33A[]; /* @source 0x801EC33A @kind data */
extern u8 slotTargetXTable[]; /* @source 0x801EC364 @kind data */
extern u8 D_801EC368[]; /* @source 0x801EC368 @kind data */
extern u8 D_801EC36E[]; /* @source 0x801EC36E @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* @source 0x801EF000
 * @behavior Work-step handler selected through work byte 1 from the eight-word
 * table at 0x801EEC04. When the scratchpad work-object byte at offset 0xB
 * equals 3, claims one 0x78-byte action slot through 0x801E590C(1, 3),
 * truncating the index to a byte without a failure check, and stores 1 into
 * the slot byte at 0x801EC331. Publishes the work pointer in slot word
 * 0x801EC3A4, clears slot bytes 0x801EC339 and 0x801EC33A, sets slot byte
 * 0x801EC338 from (shared battle work byte 8 + 2) & 3, copies work words 0x34
 * and 0x38 and halfword 0x3E into slot fields 0x801EC364, 0x801EC368 and
 * 0x801EC36E, then advances work byte 1 through the same reloaded work
 * pointer. Takes no arguments and returns nothing. Statement order and operand
 * spelling follow the same-target siblings incrementSlotsCopyPose
 * (0x801EEE24) and stateClaimPoseSlots (0x801EF1F8), whose slot-copy bodies
 * carry the same store sequence. Unknown slot-field roles remain
 * address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClaimPoseSlot(void) {
    u8 *work;
    u8 *record;
    u8 *pose;
    u32 index;
    u8 selector;

    if (g_battle_work[0xB] == 3) {
        index = (u8)claimFreeActionSlot(1, 3) * 0x78;
        work = g_battle_work;
        D_801EC331[index] = 1;
        record = battleCurrentLocalWork;
        *(u8 **)&actionSlotPointerTable[index] = work;
        selector = record[8];
        D_801EC339[index] = 0;
        D_801EC33A[index] = 0;
        D_801EC338[index] = (selector + 2) & 3;
        pose = g_battle_work;
        *(u32 *)&slotTargetXTable[index] = *(u32 *)(pose + 0x34);
        *(u32 *)&D_801EC368[index] = *(u32 *)(pose + 0x38);
        *(u16 *)&D_801EC36E[index] = *(u16 *)(pose + 0x3E);
        pose[1]++;
    }
}
