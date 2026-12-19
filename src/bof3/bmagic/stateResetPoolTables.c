#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * body reads the cell twice, once for the work byte 0xB clear and once for the
 * work byte 1 increment, because a store issued through the loaded pointer may
 * republish the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Work-slot pool at 0x801EFA14 inside this overlay image: 32 records of
 * 0x78-byte stride whose first three bytes this body clears. The first byte is
 * the pool flags byte the shared map already binds as stateRecordFlags, the
 * byte resourceReserveFreeRecord scans for its first free record, and the two
 * bytes that follow it keep the address-anchored names the payload's own asm
 * used, which the generated undefined_syms_auto.txt binds. The original reaches
 * each field as `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` +
 * `sb %lo(ADDR)($at)` rather than through one shared record base, so every
 * addressed field keeps its own flat symbol. */
extern u8 stateRecordFlags[]; /* @source 0x801EFA14 @kind data */
extern u8 D_801EFA15[]; /* @source 0x801EFA15 @kind data */
extern u8 D_801EFA16[]; /* @source 0x801EFA16 @kind data */

/* The two shared halfword span pairs in main RAM, outside this overlay image
 * and bound by the target's generated undefined_syms_auto.txt. The loop below
 * addresses them as fixed-address arrays, while the two head-of-span copies at
 * the end read and write the same addresses through these named rows, which is
 * the form the original bytes carry. */
extern u16 D_80033C00; /* @source 0x80033C00 @kind data */
extern u16 D_80036C00; /* @source 0x80036C00 @kind data */
extern u16 D_80037C00; /* @source 0x80037C00 @kind data */
extern u16 D_8003AC00; /* @source 0x8003AC00 @kind data */

/* Shared main-RAM flag byte raised to 1 after the two halfword spans are
 * rewritten, bound by the target's generated undefined_syms_auto.txt. Its role
 * is not established here, so the name stays address-anchored. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared main-executable helpers, outside this payload and bound by the
 * target's generated undefined_funcs_auto.txt: 0x800AFD9C is the zero-argument
 * helper the exact siblings of this overlay family call at the same point, and
 * 0x8015D71C is the step helper they call with the selector 0x100. */
extern void func_800AFD9C(void); /* @source 0x800AFD9C */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EED28
 * @behavior Pool reset step of this overlay: the body clears the first three
 *           bytes of all 32 records of the work-slot pool at 0x801EFA14,
 *           walking the 0x78-byte stride with a separate offset induction
 *           variable, and calls the shared helper func_800AFD9C with no
 *           arguments. It then reads the scratchpad work object through the
 *           pointer cell at 0x1F800044 twice, clearing work byte 0xB and
 *           incrementing work byte 1, and rewrites two halfword spans with the
 *           high bit set in one pass over 0x100 halfwords: the span at
 *           0x80033C00 into 0x80037C00 and the span at 0x80036C00 into
 *           0x8003AC00, each as `src | 0x8000`. It then raises the flag byte at
 *           0x80145988 to 1, republishes the first halfword of each source span
 *           at the head of its destination span, and invokes requestResourceSelector with
 *           the selector 0x100. Takes no arguments and returns nothing; the
 *           0x18-byte frame keeps only $ra at 0x10. The pool clear, the
 *           halfword spans and the flag store follow the statement order of the
 *           exact sibling stateResetRecordPool, which owns the same 0x78-byte
 *           stride, the same span pair and the same selector; every literal,
 *           offset, record count and passed constant of this span comes from its
 *           own bytes. Representations: the pool clear as a signed loop counter
 *           measured the unsigned `sltiu` comparison this span carries only when
 *           the counter is a 16-bit unsigned local, and the two halfword spans
 *           are one shared index scaled once and added to four base registers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetPoolTables(void) {
  u16 index;
  u32 offset;
  u8 *work;

  for (index = 0; index < 0x20; index++) {
    offset = index * 0x78;
    stateRecordFlags[offset] = 0;
    D_801EFA15[offset] = 0;
    D_801EFA16[offset] = 0;
  }

  func_800AFD9C();

  work = g_battle_work;
  work[0xB] = 0;
  g_battle_work[1]++;

  for (index = 0; index < 0x100; index++) {
    PSX_PTR(u16, 0x80037C00u)[index] =
        PSX_PTR(u16, 0x80033C00u)[index] | 0x8000;
    PSX_PTR(u16, 0x8003AC00u)[index] =
        PSX_PTR(u16, 0x80036C00u)[index] | 0x8000;
  }

  paletteStageSerialState = 1;
  D_80037C00 = D_80033C00;
  D_8003AC00 = D_80036C00;
  requestResourceSelector(0x100);
}
