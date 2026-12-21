#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, declared the way this
 * target's exact sibling
 * decrementCopyTripletDirection
 * declares it. The original re-materialises the cell with its own `lui 0x1F80`
 * plus `lw 0x44` pair at every read, because a store through the loaded pointer
 * may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer in main RAM at 0x801EB4E0, outside this overlay
 * image. This target's generated undefined_syms_auto.txt binds the address and
 * the body reads words 0x34, 0x38 and 0x3C of the record as the position
 * triplet it copies, the same offsets the exact sibling above copies through
 * this cell. The role of the record is not proven here, so the name stays
 * address-anchored. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Record pointer at 0x8014638C in main RAM, outside this overlay image. This
 * body reads words 0x34 and 0x38 of the record it points to as the aim target
 * and hands their differences against the work object to the angle helper
 * below; the role of the record is not proven, so the name stays
 * address-anchored, exactly as the exact sibling above declares it. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Two-argument angle helper of the main executable, bound by this target's
 * generated undefined_funcs_auto.txt. The exact sibling above calls it with the
 * word 0x34 and 0x38 differences of the same two records and stores the answer
 * into work word 0xC, the result this body reproduces. */
extern s32 func_8017A138(s32 x, s32 y); /* @source 0x8017A138 */

/* @source 0x801EF158
 * @behavior Work byte 2 state 0 of this overlay: entry 0 of the handler pointer
 *           run whose base word sits at 0x801F0B7C, which the dispatcher at
 *           0x801EEE7C indexes with the work object's dispatch byte 2 scaled by
 *           four, so no jal in the payload names this address. It reads the
 *           shared battle record cell at 0x801EB4E0 and the scratchpad work
 *           cell at 0x1F800044 before its frame exists and copies the record's
 *           words 0x34 and 0x38 into the same offsets of the work object, then
 *           stores the record's word 0x3C there plus 0x800000; the addition is
 *           materialised with lui 0x80 because the constant does not fit an
 *           addiu. The three stores share one work-cell load held in a register.
 *           It then loads the aim record pointer at 0x8014638C before the
 *           argument differences are formed and aims the work object at that
 *           record through func_8017A138: the first difference reads work word
 *           0x34 back through the same base the copy used and the second
 *           difference fills the call delay slot.
 *           After the call the body clears work byte 0xB and stores the heading
 *           into work word 0xC through one cell read, clears work byte 0xA and
 *           byte 9 through their own cell reads, and advances dispatch byte 2 by
 *           one through a fourth cell read, so the next frame runs the
 *           following handler at 0x801EF210. Takes no arguments and returns
 *           nothing through the jr $ra at 0x801EF208; the 0x18-byte frame keeps
 *           only $ra at 0x10 across the single call. The roles of work bytes
 *           0xB, 9, 0xA and 2 and of work word 0xC are not established beyond
 *           what this body does to them, so they stay offset-anchored, and the
 *           0x800000 bias is written as the literal constant it is.
 * @status partial
 * @match 86.96
 * @residual Allocation residual, measured live on this source whose statement order,
 *           call order, constants and size agree with the original at 184 bytes
 *           (40 of 46 instructions match). The first difference sits at +0x60,
 *           where the post-call work-cell reads allocate the first pointer to
 *           $a1 and the second to $v1 where the original keeps them in $v1 and
 *           $a0. Live shape variants at the same size: a dedicated post-call
 *           cleared local (40/46), a reused cleared local for the final byte
 *           advance (35/46), reassigned record/work locals (40/46, first
 *           difference +0x70) and a fresh second pointer (39/46).
 */
void copyTripletDirection(void) {
  u8 *record;
  u8 *work;
  u8 *aim;
  u8 *cleared;
  s32 direction;

  record = battleCurrentLocalWork;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
  *(u32 *)(work + 0x3C) = *(u32 *)(record + 0x3C) + 0x800000;
  aim = battleSourceRecordState;
  direction = func_8017A138(*(s32 *)(aim + 0x34) - *(s32 *)(work + 0x34),
                            *(s32 *)(aim + 0x38) - *(s32 *)(work + 0x38));
  work = g_battle_work;
  work[0xB] = 0;
  cleared = g_battle_work;
  *(s32 *)(work + 0xC) = direction;
  cleared[9] = 0;
  g_battle_work[0xA] = 0;
  g_battle_work[2]++;
}
