#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern u16 D_801492D8; /* @source 0x801492D8 @kind unknown */
extern u8 D_801F0C58[]; /* @source 0x801F0C58 @kind data */
extern u8 D_801F0C5C[]; /* @source 0x801F0C5C @kind data */
extern u8 D_801F0C91[]; /* @source 0x801F0C91 @kind data */
extern u8 D_801F0C99[]; /* @source 0x801F0C99 @kind data */
extern u8 D_801F0C9A[]; /* @source 0x801F0C9A @kind data */
extern u8 D_801F0C9B[]; /* @source 0x801F0C9B @kind data */
extern u8 D_801F0CED[]; /* @source 0x801F0CED @kind data */
extern u8 D_801F0D04[]; /* @source 0x801F0D04 @kind data */
extern s32 claimFreeRecord(void); /* @source 0x801F0B8C @kind function */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF310
 * @behavior Per-frame work handler of this overlay, entry two of the six-word
 *           handler table at 0x801F0C40 that callWorkStepTable indexes with
 *           work byte 1, so the payload holds no jal to it. It reads the work
 *           object through the scratchpad pointer cell at 0x1F800044, adds work
 *           words 0xC and 0x10 to words 0x34 and 0x38, subtracts word 0x20
 *           from word 0x14, stores record word 0x3C plus work word 0x14 into
 *           work word 0x3C and adds 6 to work byte 0xB. When the low two bits of the shared word
 *           at 0x80143E6C are zero it claims one record through
 *           claimFreeRecord; an answer other than 0xFF, truncated to a byte and
 *           scaled by the 0x78-byte slot stride, receives state byte 1 at
 *           +0x01, byte 1 at +0x09 and the scratchpad work pointer in its +0x74
 *           word, then work byte 4 is incremented. It then decrements work byte
 *           9 and returns while that countdown is nonzero. On zero it runs 0x20
 *           claim passes with a byte index: each answer other than 0xFF, scaled
 *           the same way, clears state byte +0x01, publishes the record pointer
 *           from 0x801EB4E0 in the +0x74 word, sets +0x0B to index & 7, sets
 *           +0x09 to (index >> 3) * 3 + 1, copies the byte at index >> 3 of the
 *           table at 0x801F0C58 into +0x5D, copies the byte at index >> 3 of
 *           the table at 0x801F0C5C into +0x0A, and increments the shared
 *           record byte 0xB. After the loop it adds 0x14 to the halfword at
 *           0x801492D8, requests resource 0x101 through 0x8015D71C, seeds work
 *           byte 9 with 8 and advances work byte 2 by one. Takes no arguments,
 *           returns nothing and reads or writes no other state. The 0x18-byte
 *           frame keeps $ra and $s0. The claim test, byte scaling and 0x78
 *           stride follow statePoolSourceActivate and the exact sibling
 *           initWorkSlotTables.
 * @status partial
 * @match 80.71
 * @residual 113/140 instructions, 560-byte target; claim loop register assignment and store schedule differ at +0x010c
 */
void stateSeedLocalPool(void) {
  u32 *work32;
  u8 *published;
  u8 *updatedWork;
  u8 *record;
  u16 *half;
  u32 slotOffset;
  u32 offset;
  u32 row;
  u8 slot;
  u8 seedSlot;
  u8 index;

  work32 = (u32 *)g_battle_work;
  work32[0xD] += work32[3];
  work32[0xE] += work32[4];
  work32[5] -= work32[8];
  work32[0xF] = *(u32 *)(battleCurrentLocalWork + 0x3C) + work32[5];
  ((u8 *)work32)[0xB] += 6;
  if ((D_80143E6C & 3) == 0) {
    slot = (u8)claimFreeRecord();
    if (slot != 0xFF) {
      slotOffset = slot << 4;
      slotOffset -= slot;
      slotOffset <<= 3;
      published = g_battle_work;
      D_801F0C91[slotOffset] = 1;
      D_801F0C99[slotOffset] = 1;
      updatedWork = g_battle_work;
      *(u32 *)&D_801F0D04[slotOffset] = (u32)published;
      updatedWork[4]++;
    }
  }
  if (--g_battle_work[9] == 0) {
    for (index = 0; index < 0x20; index++) {
      seedSlot = (u8)claimFreeRecord();
      if (seedSlot != 0xFF) {
        offset = seedSlot << 4;
        offset -= seedSlot;
        offset <<= 3;
        record = battleCurrentLocalWork;
        D_801F0C91[offset] = 0;
        *(u32 *)&D_801F0D04[offset] = (u32)record;
        row = index >> 3;
        D_801F0C9B[offset] = index & 7;
        D_801F0C99[offset] = row * 3 + 1;
        D_801F0CED[offset] = D_801F0C58[row];
        D_801F0C9A[offset] = D_801F0C5C[row];
        battleCurrentLocalWork[0xB]++;
      }
    }
    half = &D_801492D8;
    *half = *half + 0x14;
    requestResourceSelector(0x101);
    g_battle_work[9] = 8;
    g_battle_work[2]++;
  }
}
