#include "bof3/scenario/scena16_internal.h"

/* @source 0x801F6F30
 * @behavior Stages the SCENA16 route-path-2 resource/object setup sequence that
 * the primary route switch at 0x801F6D90 reaches for world id 2, so this
 * function receives the gate already taken. It first runs the two-stage wait
 * testSharedFlagBit(D_8014686C, 2): on a zero return it clears the scenario
 * progress word at 0x80146864, reruns func_80154FD8(0x300) and
 * func_801C601C(0), raises the shared ramp channel D_801492D8 by 0xAA, stores
 * the object byte findFreeRecord() in scratchpad 0x1F800000 and, unless that
 * byte is 0xFF, seeds that object's 0x74-byte row at 0x80143FC8 (+0 = 1,
 * +5 = 0x13, the word D_801492D8 - 0xAA at +0x64, the signed halfwords
 * D_801492DA and D_801492DC at +0x68/+0x6C and +9 = 0x40); it then runs
 * func_8015C100(), commits the front selector word pair sharedPositionXState =
 * 0x330000/sharedPositionYState = 0x400000 and calls setSharedFlagBit(D_8014686C, 2). When
 * the first wait instead returns nonzero it retries through
 * testSharedFlagBit(D_8014686C, 10) and, on a zero return, calls
 * setSharedFlagBit(D_8014686C, 10), func_801BE1B0(0) and rebases the fixed-point
 * channel pair renderPairXState = 0x260000/D_8014930C = 0x1B8000. Takes no arguments
 * and returns nothing; the address is the single jal target of the SCENA16
 * primary route switch for world id 2.
 *
 * Shape notes from the original bytes. The shared ramp channel keeps one
 * callee-saved `u16 *` across the findFreeRecord call: the increment reads it
 * unsigned (`lhu`) while the +0x64 row word re-reads the same local through
 * `(s16)`, so the compiler folds the sign extension into an `lh` instead of
 * re-materialising `lui`/`addiu` for 0x801492D8. The progress word is stored
 * through a nonvolatile `u32` view of the bound word and the front selector pair
 * reads back non-volatile, because volatile stores block the delay-slot fills
 * the original shows: `li a0,0x300` belongs to the func_80154FD8 call and
 * `li a1,2` to the closing setSharedFlagBit call. The trailing
 * setSharedFlagBit argument also reads 0x8014686C through a non-volatile view, so
 * that load hoists above the two selector stores. Row stores spell one extern
 * base per field because the original re-materialises `lui at,0x8014` for every
 * statement. Same body as the exact SCENA00 sibling func_801F9644
 * (0x801F9644), which carries the D_80143F00 = 2 gate in its own body because
 * that overlay reaches it from a table instead of this route switch.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stageRoutePath2Setup(void) {
  u8 *scratch;
  u16 *ramp;
  u8 index;
  u32 flag_word;

  if (testSharedFlagBit(D_8014686C, 2) == 0) {
    *(u32 *)&g_ScenarioProgress = 0u;
    func_80154FD8(0x300u);
    func_801C601C(0u);
    ramp = (u16 *)&D_801492D8;
    *ramp = (u16)(*ramp + 0xaau);
    index = findFreeRecord();
    scratch = &scratchpadTypeFlagsTable;
    *scratch = index;

    if (index != 0xffu) {
      recordTable[(u32)index * 0x74u] = 1u;
      frontEntryHandlerState[(u32)*scratch * 0x74u] = 0x13u;
      *(s32 *)(entryOriginXTable + (u32)*scratch * 0x74u) =
          (s32)(s16)*ramp - 0xaau;
      *(s32 *)(entryOriginYTable + (u32)*scratch * 0x74u) =
          (s32)(s16)D_801492DA;
      *(s32 *)(entryOriginZTable + (u32)*scratch * 0x74u) =
          (s32)(s16)D_801492DC;
      frontEntryValueTable[(u32)*scratch * 0x74u] = 0x40u;
    }

    func_8015C100();
    flag_word = *(u32 *)&D_8014686C;
    sharedPositionXState = 0x330000u;
    sharedPositionYState = 0x400000u;
    setSharedFlagBit(flag_word, 2);
  } else if (testSharedFlagBit(D_8014686C, 10) == 0) {
    setSharedFlagBit(D_8014686C, 10);
    func_801BE1B0(0u);
    renderPairXState = 0x260000u;
    D_8014930C = (s32)0x1b8000u;
  }
}
