#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-materialises the cell before every access
 * group that follows a store through the loaded pointer or a call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad angle halfword at 0x1F800004. The body stores work byte 0xB
 * shifted left eight into it at halfword width and hands the same signed
 * halfword to the first rotator; the second rotator reads the cell back, so the
 * original folds the base once into a saved register instead of re-materialising
 * it at the two accesses. */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image. Its
 * words 0x34 and 0x38 anchor the two cursor words the rotator samples are added
 * to, and its word 0x3C is copied into the same work word; its role beyond those
 * reads is not established, so the name stays address-anchored. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine samples
 * of a 12-bit turn in the fixed-point scale the `>> 12` products below divide
 * out. Both are called with the signed halfword angle alone. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* @source 0x801F002C
 * @behavior Per-frame work-handler step of this overlay: entry 10 of the
 *           thirteen-word handler run based at 0x801F06DC that the byte-2
 *           dispatcher copies and indexes with work object byte 2. No jal word
 *           of the payload targets this address, so it takes no arguments and
 *           returns nothing. It reads the scratchpad work-object pointer cell at
 *           0x1F800044 before its frame is created and seeds the scratchpad
 *           halfword at 0x1F800004 from work byte 0xB shifted left eight, passing
 *           the signed halfword angle to mathSineFixed. It then reads the shared
 *           battle work record pointer at 0x801EB4E0 and the work pointer cell
 *           once each and stores record word 0x34 plus twenty-four times that
 *           sample into work word 0x34. Reading the scratchpad angle for
 *           mathCosineFixed, it adds twenty-four times that answer to record word
 *           0x38 into work word 0x38 over a second read of each pointer cell. The
 *           shared record word 0x3C is loaded into a local and copied into work
 *           word 0x3C, with the work byte 9 store of 8 written between the load and
 *           that store because a byte store and a record load may alias. It
 *           closes by setting work byte 0xA to 0x10 and incrementing work byte 2,
 *           each over its own fresh read of the pointer cell, so the byte-2
 *           dispatcher leaves this entry for the next one of the run.
 *           The 0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10, the scratchpad
 *           angle base. The statement order, cell reload points and declaration
 *           style follow two exact siblings: the head, the scratchpad angle seed
 *           and the `>> 12` products come from mathAngleAccumulateAdvance beside
 *           it at 0x801F010C, which seeds the same cell and accumulates its
 *           samples with its own multiplier and countdown, and the closing group
 *           comes from stateSeedRandomScale, which copies a record word into work
 *           word 0x3C, sets work byte 9, sets work byte 0xA to 0x10 and advances
 *           work byte 2 over the same fresh cell reads. The record-anchored pair
 *           of cursor words, the multiplier twenty-four, the resource-free copy
 *           of word 0x3C, the 8 and the 0x10 come from this span's own bytes.
 *           Roles of work bytes 9, 0xA, 0xB and 2 and of the record words stay
 *           offset-anchored.
 *           Representation notes: one shared record pointer local for both
 *           groups and one shared work pointer local measured 41 of 56
 *           instructions and 224 bytes with the record pointer left in the
 *           argument register instead of being tied to the loaded word, because
 *           a single local of the body spans both groups and the call between
 *           them; giving each group its own record and work local restored the
 *           tie and the second group register and measured 56 of 56
 *           instructions and 224 of 224 bytes. Inlining the record reads instead
 *           measured 41 of 56 for the first group and 54 of 56 with both groups
 *           inlined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void mathAngleRecordAccumulate(void) {
  s16 *cell;
  s32 angle;
  s32 sample;
  u32 word3C;
  u8 *work;
  u8 *record;
  u8 *record2;
  u8 *work2;

  angle = g_battle_work[0xB] * 0x100;
  cell = &scratchpadAngleState;
  *cell = angle;
  sample = mathSineFixed((s16)angle);
  record = battleCurrentLocalWork;
  work = g_battle_work;
  *(s32 *)(work + 0x34) = *(s32 *)(record + 0x34) + sample * 24;
  sample = mathCosineFixed(*cell);
  record2 = battleCurrentLocalWork;
  work2 = g_battle_work;
  *(s32 *)(work2 + 0x38) = *(s32 *)(record2 + 0x38) + sample * 24;
  word3C = *(u32 *)(record2 + 0x3C);
  work2[9] = 8;
  *(u32 *)(work2 + 0x3C) = word3C;
  g_battle_work[0xA] = 0x10;
  g_battle_work[2]++;
}
