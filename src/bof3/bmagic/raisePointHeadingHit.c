#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, declared the way this
 * target's exact sibling
 * raisePointHeadingIs
 * declares it: the original re-materialises the cell with its own `lui 0x1F80`
 * plus `lw 0x44` pair at every read, because a store through the loaded pointer
 * may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Record pointer at 0x8014638C in main RAM, outside this overlay image and
 * bound by this target's generated undefined_syms_auto.txt. The body reads words
 * 0x34, 0x38 and 0x3C as the point it hands to the point helper and as the
 * origin of the heading difference. The role of the record is not proven here,
 * so the name stays address-anchored, as in the exact sibling above. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Shared battle target byte at 0x80146384 in main executable RAM, outside this
 * overlay image and bound by this target's generated undefined_syms_auto.txt.
 * The body loads it unsigned and passes it to the shared helper below. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Point helper of the main executable, bound by this target's generated
 * undefined_funcs_auto.txt. The exact siblings raisePointHeadingIs and
 * renderPointHeadingHit declare the same prototype and pass a stack point
 * triple plus an element they never set and a size literal. */
extern void func_800AF3A0(s32 x, s32 y, s32 z, s32 depth, s32 size); /* @source 0x800AF3A0 */

/* Two-argument angle helper of the main executable, bound by this target's
 * generated undefined_funcs_auto.txt. The exact sibling raisePointHeadingIs
 * calls it with the word 0x34 and 0x38 differences of the same two records and
 * stores the answer into work word 0xC, which is what this body does. */
extern s32 func_8017A138(s32 x, s32 y); /* @source 0x8017A138 */

/* Shared main-executable hit test, bound by this target's generated
 * undefined_funcs_auto.txt. The exact sibling renderPointHeadingHit passes the
 * record pointer and the constant 0x8000 and tests the returned word against
 * zero; this body takes its trigger arm when the answer is non-zero. */
extern u32 func_800AF66C(u8 *record, u32 size); /* @source 0x800AF66C */

/* Shared main-executable helper called with the shared battle target byte and
 * the literal 0x10, the same call the exact sibling renderPointHeadingHit makes
 * after its own work steps. */
extern void raiseBattlerStatusFlag(u8 arg0, s32 arg1); /* @source 0x800A9610 */

/* Shared main-executable effect resource helper, reached with resource 0x101
 * by this body; the exact sibling renderPointHeadingHit reaches the same
 * helper with 0x18. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF210
 * @behavior Work byte 2 state 1 of this overlay: entry 1 of the handler pointer
 *           run whose base word sits at 0x801F0B7C, which the dispatcher at
 *           0x801EEE7C indexes with the work object's dispatch byte 2 scaled by
 *           four, so no jal in the payload names this address. It reads the
 *           scratchpad work object through the pointer cell at 0x1F800044
 *           before its frame exists and raises its byte 9 by four only when that
 *           byte is below 0x10, the unsigned test materialising the sum in the
 *           branch delay slot.
 *           It then loads the record pointer cell at 0x8014638C once into $s0
 *           and builds a stack point triple from that record: word 0x34 and word
 *           0x38 shifted right by nine and biased by minus 0x4000, and word 0x3C
 *           plus 0x1000000 shifted right by 17, the 0x1000000 materialised with
 *           lui 0x100 because the constant does not fit an addiu. The three
 *           words sit at 0x18, 0x1C and 0x20 of the frame. The triple is passed
 *           to the point helper func_800AF3A0 together with the fourth frame
 *           word at 0x24, which the body never writes, and the size literal 0x40
 *           stored at 0x10 as the helper fifth argument.
 *           After the call it re-reads the cell and copies work word 0xC into
 *           work word 0x10, the stored heading into the previous-heading slot,
 *           while the same group re-reads work words 0x34 and 0x38 into argument
 *           registers before that store. It then computes the heading toward the
 *           0x8014638C record through func_8017A138 from that record word 0x34
 *           minus work word 0x34 and record word 0x38 minus work word 0x38, the
 *           second difference filling the call delay slot, and stores the
 *           heading into work word 0xC in the delay slot of the hit test call.
 *           That call func_800AF66C(record, 0x8000) fills the delay slot with
 *           the heading store and, when it answers zero, the body forms the
 *           masked heading difference: it loads work words 0x10 and 0xC through
 *           one cell read, masks both to their low 0xFFF bits, subtracts and
 *           stores the result into work word 0x10; when the difference is
 *           negative it stores the negation ~diff + 1 there instead. It reloads
 *           work word 0x10 through a fresh cell read and takes the trigger arm
 *           only when that word minus 0x601 stays below 0x3FF unsigned.
 *           The trigger arm calls raiseBattlerStatusFlag(D_80146384, 0x10), then
 *           requestResourceSelector(0x101), sets work byte 9 to 0x10 through a fresh cell
 *           read and advances work byte 2 by one through a further cell read.
 *           Takes no arguments and returns nothing through the jr $ra at
 *           0x801EF39C; the 0x30-byte frame keeps $ra at 0x2C and $s0 at 0x28.
 *           The roles of work bytes 9 and 2 and of work words 0xC and 0x10, of
 *           the shared record fields and of the 0x601 and 0x3FF range are not
 *           established beyond what this body does to them, so they stay
 *           offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void raisePointHeadingHit(void) {
  s32 point[4];
  u8 *record;
  u8 *work;
  s32 heading;
  s32 diff;

  if (g_battle_work[9] < 0x10) {
    g_battle_work[9] += 4;
  }
  record = battleSourceRecordState;
  point[0] = (*(s32 *)(record + 0x34) >> 9) - 0x4000;
  point[1] = (*(s32 *)(record + 0x38) >> 9) - 0x4000;
  point[2] = (*(s32 *)(record + 0x3C) + 0x1000000) >> 17;
  func_800AF3A0(point[0], point[1], point[2], point[3], 0x40);
  *(s32 *)(g_battle_work + 0x10) = *(s32 *)(g_battle_work + 0xC);
  heading = func_8017A138(*(s32 *)(record + 0x34) - *(s32 *)(g_battle_work + 0x34),
                          *(s32 *)(record + 0x38) - *(s32 *)(g_battle_work + 0x38));
  *(s32 *)(g_battle_work + 0xC) = heading;
  if (func_800AF66C(record, 0x8000) == 0) {
    diff = (*(s32 *)(g_battle_work + 0x10) & 0xFFF) -
           (*(s32 *)(g_battle_work + 0xC) & 0xFFF);
    *(s32 *)(g_battle_work + 0x10) = diff;
    if (diff < 0) {
      *(s32 *)(g_battle_work + 0x10) = ~diff + 1;
    }
    work = g_battle_work;
    if (*(u32 *)(work + 0x10) - 0x601u >= 0x3FFu) {
      return;
    }
  }
  raiseBattlerStatusFlag(D_80146384, 0x10);
  requestResourceSelector(0x101);
  g_battle_work[9] = 0x10;
  g_battle_work[2]++;
}
