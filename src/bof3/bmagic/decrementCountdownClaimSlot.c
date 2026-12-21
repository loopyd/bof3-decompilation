#include "bof3/bof3.h"

u8 stepActiveWorkSequence(void); /* @source 0x8014DAEC */
void requestResourceSelector(u32 arg0); /* @source 0x8015D71C */

/* Shared main-executable service, bound by this target's map row. */
u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Scratchpad work-object pointer cell, already bound by this target's map row
 * g_battle_work = 0x1F800044. Every read re-materialises the cell address with
 * its own lui/lw pair, which is what the original emits before the countdown
 * decrement, before the publication below and after the readiness helper. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle target byte in the main executable, outside this overlay's
 * image: it indexes the 0x140-byte-stride local work-record array, exactly as
 * the sibling lifts selectRecordClearClear and publishRecordSelectSequence use
 * it. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */

/* Shared battle target byte in the main executable, outside this overlay's
 * image: the class lookup below indexes the local work-record class byte with
 * it, the same index the sibling lifts forwardBattleRaiseIs and
 * setupActionSlotPool read. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Local work-record array in the main executable, outside this overlay's
 * image: 0x140 bytes per record, selected by the battle target byte. The
 * original reaches it with its own base materialisation, so it keeps a flat
 * symbol. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */

/* Class byte +0x79 of the same 0x140-byte local work records. The original
 * reaches it with its own displacement (lui $at,%hi / addu $at,$at,index /
 * lbu %lo), so it keeps a flat symbol instead of the record pointer above. */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 @kind data */

/* State byte and work-pointer word of the queued action-slot store at
 * 0x801EC330, whose 0x78-byte stride these two accesses scale by. The original
 * reaches both with `lui $at,%hi(SYM)` + `addu at,at,index*0x78` + `sb|sw
 * %lo(SYM)(at)` rather than a shared record base, so each addressed byte keeps
 * its own flat symbol; the two are byte +0x01 and word +0x74 of the same entry,
 * as in the exact sibling decrementQueueSlotPointer. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* @source 0x801EEF24
 * @behavior Entry 1 of both five-entry work-byte-3 handler tables at
 *           0x801EEC10 (0x801EEEA8, 0x801EEF24, 0x801EF070, 0x801EF138,
 *           0x801EF2A0) and 0x801EEC24 (0x801EEEA8, 0x801EEF24, 0x801EF388,
 *           0x801EF484, 0x801EF2A0). The scratchpad work-object pointer cell at
 *           0x1F800044 is read once, before this function's 0x18-byte frame is
 *           created, and the work-object byte at offset 0x9 is decremented with
 *           a byte-width read-modify-write whose truncated result is tested; the
 *           arm runs only on expiry. That arm reads the shared battle target
 *           byte 0x80146384, indexes the class byte 0x80145F09 with its
 *           0x140-byte stride, and invokes requestResourceSelector with 0x101 when that
 *           class byte is nonzero and 0x100 when it is zero. Every path then
 *           reads the battle target byte 0x80146374, saves the scratchpad cell,
 *           publishes the 0x140-byte-stride local work record partyWorkRecordTable +
 *           battler * 0x140 at that cell and polls the readiness helper
 *           stepActiveWorkSequence. When the helper answers zero the body restores the
 *           saved work object and returns. Otherwise it re-reads the cell,
 *           raises bit 0x40 of the published record's byte 0, restores the saved
 *           work object, clears that object's byte 0xB, claims a battle
 *           action-slot entry through claimFreeActionSlot(1, 0x44), scales the
 *           returned index by the 0x78-byte entry stride, stores 4 into entry
 *           byte +0x01 and the work-object pointer into entry word +0x74, each
 *           slot store reading the cell again, and finally increments the saved
 *           object's byte 3. Frame 0x18 with $ra and the saved cell only,
 *           because of the two helper calls; it takes no arguments, returns
 *           nothing and reads or writes no other state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountdownClaimSlot(void) {
    u8 *work;
    u8 *saved;
    u8 *queued_work;
    u8 *arm_work;
    u8 countdown;
    u32 slot;
    u32 offset;

    work = g_battle_work;
    countdown = work[9] - 1;
    work[9] = countdown;
    if (countdown == 0) {
        if (workRecordField79Table[D_80146384 * 0x140] == 0) {
            requestResourceSelector(0x100);
        } else {
            requestResourceSelector(0x101);
        }
    }
    saved = g_battle_work;
    g_battle_work = &partyWorkRecordTable[actingBattlerIndexState * 0x140];
    if (stepActiveWorkSequence() == 0) {
        g_battle_work = saved;
    } else {
        g_battle_work[0] |= 0x40;
        g_battle_work = saved;
        saved[0xB] = 0;
        slot = (u8)claimFreeActionSlot(1u, 0x44u);
        offset = slot * 0x78;
        queued_work = g_battle_work;
        D_801EC331[offset] = 4;
        arm_work = g_battle_work;
        *(u32 *)&actionSlotPointerTable[offset] = (u32)queued_work;
        arm_work[3]++;
    }
}
