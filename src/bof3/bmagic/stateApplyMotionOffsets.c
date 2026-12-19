#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044. This target's map binds no
 * name there, so the cell is declared at its address-anchored name. A store
 * through the loaded pointer may alias the cell, so the original re-reads it
 * with its own lui/lw pair at each access group: the guard decrement, the
 * record stamp, the two offset stores, the accumulate block and the three
 * trailing work-byte updates. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C in main-executable RAM,
 * outside this overlay image and bound by this target's generated
 * undefined-syms table. The loaded pointer stays in the saved register across
 * both shared calls, so the cell is read once for the whole arm. Its role is
 * not proven, so the name keeps the address anchor. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Three-word per-work-byte offset table at 0x801EF424, in this payload's tail
 * data block. Every entry is 12 bytes: word 0 feeds work word 0x0C, word 4
 * feeds work word 0x10 and word 8 is added to the shared record word 0x3C. The
 * field roles beyond those three uses are not established, so they stay
 * offset-anchored. */
typedef struct BmagicMagic14503KindOffset {
  u32 unk_00;
  u32 unk_04;
  u32 unk_08;
} BmagicMagic14503KindOffset;

extern BmagicMagic14503KindOffset D_801EF424[]; /* @source 0x801EF424 @kind data */

/* Shared main-executable setup helper at 0x801DD350, called once with the work
 * pointer and no answer used. */
extern void func_801DD350(u8 *arg0); /* @source 0x801DD350 @kind function */

/* Shared main-executable helper at 0x800AF764, called once after the record
 * accumulation with no answer used. */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 @kind function */

/* @source 0x801EEEE8
 * @behavior Entry 1 of this overlay's four-entry handler run at 0x801EF414
 *           (0x801EEE70, 0x801EEEE8, 0x801EF034, 0x801EF0A0), whose word at
 *           0x801EF418 holds this address and which the dispatcher at
 *           0x801EEE2C selects on unsigned byte 0x01 of the scratchpad work
 *           object published at the pointer cell 0x1F800044. It decrements
 *           that object's unsigned byte 0x09 by one at byte width and tests the
 *           stored byte truncated to eight bits, leaving through the shared
 *           epilogue unless the result is zero. On the zero path it reads the
 *           shared battle record pointer cell 0x8014638C and copies that
 *           record's byte 0x08 into work byte 0x08. Over one work-pointer read
 *           it then reads work byte 0x0B twice, scaling each reading by the
 *           12-byte stride of the offset table at 0x801EF424: word 0 of the
 *           selected entry is stored into work word 0x0C and word 4 into work
 *           word 0x10. It calls the shared helper at 0x801DD350 with that work
 *           pointer, re-reads the pointer cell and adds the record's words 0x34
 *           and 0x38 to work words 0x34 and 0x38. It adds the record's word
 *           0x3C to word 8 of the entry selected by work byte 0x0B and stores
 *           the sum into work word 0x3C in the call delay slot as it invokes
 *           the shared helper at 0x800AF764. Finally, through three separate
 *           cell reads, it clears work byte 0x09, clears work byte 0x0A and
 *           increments work byte 0x02 by one. Takes no arguments, returns
 *           nothing and reads or writes no other state; the 0x18-byte frame
 *           keeps $ra at 0x14 and $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplyMotionOffsets(void) {
  u8 *record;
  u8 *pos;
  u8 *acc;

  if (--D_1F800044[9] == 0) {
    record = battleSourceRecordState;
    D_1F800044[8] = record[8];
    pos = D_1F800044;
    *(u32 *)(pos + 0xC) = D_801EF424[pos[0xB]].unk_00;
    *(u32 *)(pos + 0x10) = D_801EF424[pos[0xB]].unk_04;
    func_801DD350(pos);
    acc = D_1F800044;
    *(s32 *)(acc + 0x34) = *(s32 *)(record + 0x34) + *(s32 *)(acc + 0xC);
    *(s32 *)(acc + 0x38) = *(s32 *)(record + 0x38) + *(s32 *)(acc + 0x10);
    *(s32 *)(acc + 0x3C) = *(s32 *)(record + 0x3C) + D_801EF424[acc[0xB]].unk_08;
    updateBattleWorkPass();
    D_1F800044[9] = 0;
    D_1F800044[0xA] = 0;
    D_1F800044[2]++;
  }
}
