#include "bof3/bof3.h"

extern u8 stateRecordFlags[]; /* @source 0x801EF8C0 @kind data */
extern u8 D_801EF8C1[]; /* @source 0x801EF8C1 @kind data */
extern u8 D_801EF8C2[]; /* @source 0x801EF8C2 @kind data */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 D_80146384; /* @source 0x80146384 @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */
extern u32 func_801DB524(u32 arg0); /* @source 0x801DB524 @kind function */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* @source 0x801EED04
 * @behavior Initial stage 0 of this overlay: entry word 0 of the two-word
 *           pointer run that dispatchWorkState copies into its frame and
 *           selects by scratchpad work byte 1, so no jal names this span. It
 *           clears bytes 0x00, 0x01 and 0x02 of all 0x40 records of the
 *           0x78-byte-stride stateRecordFlags pool at 0x801EF8C0. It then clears
 *           work byte 0xB and increments work byte 1, handing the next frame to
 *           stateRaiseFlagInvoke. It reads the shared battle target byte at
 *           0x80146384 and, with bit 0x40 set, walks the eight enemy selectors
 *           3 through 10, otherwise the three party selectors 0 through 2. A
 *           selector is skipped when the shared battler helper func_801DB524
 *           returns nonzero for the masked selector. Every other selector claims
 *           an action slot through func_801E590C with class 1 and mode 0x6B; the
 *           claimed entry of the shared action-slot pool at 0x801EC330 receives
 *           byte +0x01 cleared, byte +0x04 set to the selector, byte +0x09 set
 *           to (work byte 0xB << 4) + 1, and word +0x74 set to the work-object
 *           pointer read from the scratchpad cell 0x1F800044, after which work
 *           byte 0xB is incremented through its own read of that cell. It then
 *           copies sixteen unsigned halfwords from 0x80036C00 unchanged into
 *           0x8003AC00, stores 1 into the shared byte 0x80145988 and invokes
 *           requestResourceSelector with 0x100. Takes no arguments and returns nothing;
 *           the 0x20-byte frame keeps ra at 0x18, s1 at 0x14 and s0 at 0x10
 *           across the calls. The roles of the action-slot fields and of the
 *           two shared tables remain offset- and address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePerEligibleOrdinal(void) {
  u8 index;
  u8 slot;
  u8 *published;
  u8 *record;
  u32 offset;
  u32 slotOffset;

  for (index = 0; index < 0x40; index++) {
    offset = index * 0x78;
    stateRecordFlags[offset] = 0;
    D_801EF8C1[offset] = 0;
    D_801EF8C2[offset] = 0;
  }

  g_battle_work[0xB] = 0;
  g_battle_work[1]++;

  if (D_80146384 & 0x40) {
    for (index = 0; index < 8; index++) {
      if ((u8)func_801DB524((u8)(index + 3)) == 0) {
        slot = (u8)func_801E590C(1, 0x6B);
        slotOffset = slot << 4;
        slotOffset -= slot;
        slotOffset <<= 3;
        published = g_battle_work;
        D_801EC331[slotOffset] = 0;
        D_801EC334[slotOffset] = (u8)(index + 3);
        record = g_battle_work;
        *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
        D_801EC339[slotOffset] = (record[0xB] << 4) + 1;
        g_battle_work[0xB]++;
      }
    }
  } else {
    for (index = 0; index < 3; index++) {
      if ((u8)func_801DB524(index) == 0) {
        slot = (u8)func_801E590C(1, 0x6B);
        slotOffset = slot << 4;
        slotOffset -= slot;
        slotOffset <<= 3;
        published = g_battle_work;
        D_801EC331[slotOffset] = 0;
        D_801EC334[slotOffset] = index;
        record = g_battle_work;
        *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
        D_801EC339[slotOffset] = (record[0xB] << 4) + 1;
        g_battle_work[0xB]++;
      }
    }
  }

  index = 0;
  do {
    PSX_PTR(u16, 0x8003AC00u)[index] = PSX_PTR(u16, 0x80036C00u)[index];
    index++;
  } while (index < 0x10);

  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
}
