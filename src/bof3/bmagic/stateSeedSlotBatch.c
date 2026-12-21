#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. This body loads the cell once and reaches the work words
 * 0x14, 0x20, 0x3C and the countdown byte 9 through that one load; the later
 * store groups re-read it because a store through the loaded pointer may alias
 * the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image and
 * already bound by this target's generated undefined_syms_auto.txt. Word 0x3C is
 * the record's published position depth and byte 0xB its shared countdown. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Action-slot pool whose 0x78-byte stride these accesses scale by. The original
 * reaches each field as `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` +
 * `sb|sw %lo(ADDR)($at)` rather than through one shared record base, so every
 * addressed field keeps its own flat symbol: the state byte at +0x01, the slot
 * index byte at +0x0A and the pointer word at +0x74 of one entry. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared halfword channel at 0x801492D8, in the main executable and outside
 * this overlay payload, so the target's generated undefined_syms_auto.txt
 * already binds it. The body loads it with lhu and stores it with sh. */
extern u16 D_801492D8; /* @source 0x801492D8 @kind unknown */

/* Shared main-executable slot allocator, outside this payload, already bound by
 * the generated undefined_funcs_auto.txt under this row name; the sibling
 * overlays name the same address claimFreeActionSlot. It returns the index of
 * the entry it claimed, which this body truncates to a byte and scales by
 * 0x78. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable effect resource helper, reached with resource 0x101. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF148
 * @behavior Per-frame work-handler step of this overlay, entry three of the
 *           three-word code pointer run at 0x801EEC04 whose word at 0x801EEC0C
 *           holds this function address. It reads the scratchpad work object
 *           through the pointer cell at 0x1F800044, subtracts the work word 0x20
 *           from the work word 0x14 in place, and publishes the shared record
 *           word 0x3C plus that word 0x14 into work word 0x3C; the same loaded
 *           pointer then supplies the unsigned byte 9 countdown (lbu / addiu -1 /
 *           sb / andi 0xFF / bnez), so the rest of the body runs only when that
 *           countdown reaches zero. On zero it calls requestResourceSelector(0x101) and
 *           then claims eight action slots in a loop with (1, 0x60): each
 *           iteration truncates the claimed index to a byte, scales it by the
 *           0x78-byte slot stride and writes state byte 2 into the entry's
 *           +0x01, the loop index into its +0x0A and the shared record pointer
 *           into its +0x74 word, then increments the shared record byte 0xB.
 *           Each loop iteration takes its own load of the record cell for the
 *           increment (the queued local) beside the one it publishes.
 *           After the loop it adds 0x14 to the shared halfword at 0x801492D8,
 *           re-reads the cell, seeds work byte 9 with 8 and advances work byte 2
 *           by one, which moves the dispatcher to the next byte-2 step. Takes no
 *           arguments, returns nothing and reads or writes no other state. The
 *           0x20-byte frame keeps $ra at 0x18 and $s1/$s0 at 0x14/0x10 for the
 *           loop. The slot-claim and 0x78-stride idiom follows the exact sibling
 *           setupActionSlotPool of this same slot family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedSlotBatch(void) {
  u8 *work;
  u8 *published;
  u8 *record;
  u8 *queued;
  u16 *half;
  u32 slotOffset;
  u8 slot;
  u8 index;

  work = g_battle_work;
  record = battleCurrentLocalWork;
  *(s32 *)(work + 0x14) -= *(s32 *)(work + 0x20);
  *(s32 *)(work + 0x3C) = *(s32 *)(record + 0x3C) + *(s32 *)(work + 0x14);
  if (--work[9] == 0) {
    requestResourceSelector(0x101);
    for (index = 0; index < 8; index++) {
      slot = (u8)func_801E590C(1u, 0x60u);
      slotOffset = slot << 4;
      slotOffset -= slot;
      slotOffset <<= 3;
      published = battleCurrentLocalWork;
      D_801EC331[slotOffset] = 2;
      actionSlotSelectorTable[slotOffset] = index;
      queued = battleCurrentLocalWork;
      *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
      queued[0xB]++;
    }
    half = &D_801492D8;
    *half = *half + 0x14;
    g_battle_work[9] = 8;
    g_battle_work[2]++;
  }
}
