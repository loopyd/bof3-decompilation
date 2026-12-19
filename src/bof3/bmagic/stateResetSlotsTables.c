#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * original re-materialises the cell before every store group that follows a
 * store issued through the loaded pointer, because such a store may republish
 * the cell; the groups that touch only the object share one read. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Work-slot pool based at 0x801F0710 inside this overlay image: 64 records of
 * 0x78-byte stride whose first three bytes this body clears, the pool
 * resourceReserveFreeRecord scans at 0x801F0628 and the step handlers of this
 * overlay stamp. The original reaches each field as
 * `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` + `sb %lo(ADDR)($at)` rather
 * than through one shared record base, so every addressed field keeps its own
 * flat symbol. */
extern u8 D_801F0710[]; /* @source 0x801F0710 @kind data */
extern u8 D_801F0711[]; /* @source 0x801F0711 @kind data */
extern u8 D_801F0712[]; /* @source 0x801F0712 @kind data */

/* Action-slot pool at 0x801EC330 in main-executable RAM, whose 0x78-byte stride
 * the claimed slot index scales: the state byte at +0x01 and the word +0x74
 * that holds the published work pointer. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-RAM word pair copied into the work object cursor words 0x34 and
 * 0x38, outside this overlay's image. Their roles are not established here, so
 * the names stay address-anchored. */
extern u32 renderPairXState; /* @source 0x80149308 @kind data */
extern u32 D_8014930C; /* @source 0x8014930C @kind data */

/* Shared main-RAM flag byte raised to 1 after the two halfword spans are
 * rewritten. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared main-executable helpers. 0x800AFD9C and 0x8015D71C are the same pair
 * the exact sibling initWorkSlotTables and the bmagic step handlers call with
 * no arguments and the selector 0x100 respectively, and 0x801E590C is the slot
 * allocator the sibling overlays name claimFreeActionSlot. */
extern void func_800AFD9C(void); /* @source 0x800AFD9C */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* @source 0x801EED18
 * @behavior Work byte 1 state 0 of this overlay: entry 0 of the three-word code
 *           pointer run at 0x801EEC04 (0x801EED18, 0x801EEEB0, 0x801EEF18) that
 *           the dispatcher at 0x801EEC10 copies into its own frame and calls
 *           through work object byte 1, so no jal word in the payload names
 *           this span. It first clears the first three bytes of all 64 records
 *           of the work-slot pool at 0x801F0710, walking the 0x78-byte stride
 *           with a separate offset induction variable. It then calls the pinned
 *           helper func_800AFD9C with no arguments, reads the scratchpad work
 *           pointer cell at 0x1F800044 once and copies the shared main-RAM words
 *           0x80149308 and 0x8014930C into work words 0x34 and 0x38 while
 *           clearing work byte 0xB, re-reads the cell to seed work byte 9 with
 *           0x38, and increments work byte 1 so the dispatcher moves to entry
 *           1. It invokes requestResourceSelector with the selector 0x100, claims one
 *           action slot through 0x801E590C with class 1 and mode 0x61, scales
 *           the zero-extended returned byte by the 0x78-byte slot stride
 *           without testing a failure code, stamps slot byte 0x01 with zero and
 *           publishes the work-object pointer into slot word 0x74 over a second
 *           cell read, and counts the claim in work byte 0xB. It then rewrites
 *           two halfword spans with the high bit set: 256 halfwords from
 *           0x80036C00 into 0x8003AC00 and 16 halfwords from 0x80033C00 into
 *           0x80037C00, each as `src | 0x8000`, republishes the first halfword
 *           of each source span at the head of its destination span, and raises
 *           the flag byte at 0x80145988 to 1. Takes no arguments, returns
 *           nothing and writes no other state. The 0x18-byte frame keeps only
 *           $ra at 0x10 across the three calls. The pool clear, the slot claim
 *           and the pair of halfword spans follow the statement order of the
 *           exact sibling initWorkSlotTables, which owns the same pool stamp,
 *           stride and span pair without the leading pool clear or the record
 *           copy, and of the exact sibling stateSlotsActingHead of magic137/03,
 *           which owns the same 0x78-byte slot stamp; every literal, offset,
 *           passed constant and callee of this span comes from its own bytes.
 *           Representation notes: the pool clear written as a `for` loop over
 *           `count * 0x78` measured 65 of 102 instructions and 412 bytes, because
 *           the compiler split the three cleared fields into three separate
 *           induction pointers, and an unsigned loop counter measured 84 of 102
 *           with a sltiu test in place of this span own slti; the counter as a
 *           signed value with the increment in the loop condition, and separate
 *           source and destination locals for the second halfword span, measured
 *           102 of 102 instructions and 408 of 408 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetSlotsTables(void) {
  u8 *work;
  u8 *published;
  u8 *queued;
  u16 *source;
  u16 *target;
  u16 *source2;
  u16 *target2;
  s32 slotOffset;
  s32 count;
  s32 offset;
  u8 slot;

  count = 0;
  offset = 0;
  do {
    D_801F0710[offset] = 0;
    D_801F0711[offset] = 0;
    D_801F0712[offset] = 0;
    offset += 0x78;
  } while (++count < 0x40);

  func_800AFD9C();
  work = g_battle_work;
  *(u32 *)(work + 0x34) = renderPairXState;
  *(u32 *)(work + 0x38) = D_8014930C;
  work[0xB] = 0;
  work = g_battle_work;
  work[9] = 0x38;
  g_battle_work[1]++;
  requestResourceSelector(0x100);

  slot = (u8)func_801E590C(1u, 0x61u);
  count = 0;
  target = (u16 *)0x8003AC00;
  slotOffset = slot << 4;
  slotOffset -= slot;
  slotOffset <<= 3;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;

  source = (u16 *)0x80036C00;
  do {
    *target++ = *source++ | 0x8000;
    count++;
  } while (count < 0x100);
  count = 0;
  target2 = (u16 *)0x80037C00;
  source2 = (u16 *)0x80033C00;
  do {
    *target2++ = *source2++ | 0x8000;
    count++;
  } while (count < 0x10);
  *(u16 *)0x8003AC00 = *(u16 *)0x80036C00;
  *(u16 *)0x80037C00 = *(u16 *)0x80033C00;
  *(u8 *)0x80145988 = 1;
}
