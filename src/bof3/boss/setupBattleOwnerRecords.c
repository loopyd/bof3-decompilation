#include "bof3/bof3.h"

/* Shared battle flag byte whose 0x2 bit selects the record setup of this
 * hook, like the sibling state switches of this overlay. */
extern u8 battleStateFlags; /* @source 0x80146328 @kind unknown */

/* Shared battle flag byte four above the battle flag halfword 0x801462E8; this
 * hook tests bit 0x1 to skip the owner-2 record setup and bit 0x40 to choose
 * the resource request helper on that path. */
extern u8 battlePhaseFlagState; /* @source 0x801462ED @kind unknown */

/* Shared byte the hook raises bit 0x40 of on every path before selecting the
 * next battle mode state; sibling lifts treat it as the battle setup flag. */
extern u8 D_80145FD0; /* @source 0x80145FD0 @kind data */

/* Shared battle mode state byte the shared tail writes 6 or 7 into. */
extern u8 battleModeState; /* @source 0x80146255 @kind unknown */

/* Shared scenario progress byte the shared tail compares against 0x14 to pick
 * the battle mode state. */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind unknown */

/* Scratchpad work-record pointer cell the battle code publishes the current
 * work record into; the original reloads the cell after each call because the
 * stores through the loaded record may alias it. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* The two adjacent halfword pairs copied into the published work record at
 * +0x58 and +0x5A: the first owner's pair sits at 0x801EB688 / 0x801EB68A and
 * the second's, one 0x118-byte record stride above, at 0x801EB7A0 /
 * 0x801EB7A2. */
extern u16 D_801EB688; /* @source 0x801EB688 @kind unknown */
extern u16 D_801EB68A; /* @source 0x801EB68A @kind unknown */
extern u16 D_801EB7A0; /* @source 0x801EB7A0 @kind unknown */
extern u16 D_801EB7A2; /* @source 0x801EB7A2 @kind unknown */

/* Shared main-executable owner-record helpers: 0x800AC844 clears the 0x40 flag
 * of the record selected by the owner id, and 0x800AC754 returns the base of
 * that owner's work record. */
void clearOwnerRecordFlag40(u8 id); /* @source 0x800AC844 */
u8 *func_800AC754(u8 id); /* @source 0x800AC754 */

/* Shared main-executable lookup helper: it applies the main lookup record
 * whose id matches its argument to the active work record, so the argument
 * here is a record id. The target map binds this name at 0x8014DD3C. */
void applyMainLookupRecord(s32 entry); /* @source 0x8014DD3C */

/* Shared main-executable resource request helpers: 0x8014D6B8 requests one
 * resource by id, and 0x8014D6DC is the two-argument resource/count form. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */
void func_8014D6DC(s32 resource, s32 count); /* @source 0x8014D6DC */

/* Shared main-executable scene transition helper at 0x801C1DF0, run with
 * argument 1 on every path of this hook. */
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */

/* @source 0x800C243C
 * @behavior Second member of this overlay's battle hook trio, published into
 * the shared battle hook slot 0x801463A8 by publishHooksSeedCountdown; no jal
 * in the payload names it, so that installer's store is its only reference. It
 * tests bit 0x2 of the shared battle flag byte 0x80146328 and, while that bit
 * is set, skips the record work and runs only the shared tail. While the bit
 * is clear it runs the owner records in turn. When bit 0x1 of the shared battle
 * flag byte 0x801462ED is also clear it clears owner record 2 through
 * clearOwnerRecordFlag40(2), publishes the record func_800AC754(2) returns into
 * the scratchpad pointer cell 0x1F800044, applies main lookup record 0xF9,
 * clears bit 0 of that record's byte +0x24, tests bit 0x40 of 0x801462ED and
 * requests resource 1 through selectActiveWorkSequence when that bit is set or runs
 * func_8014D6DC(5, 4) when it is clear, then stores 1 into the record's byte
 * +0x2A. On every clear-flag path it then clears owner record 1 through
 * clearOwnerRecordFlag40(1), publishes the record func_800AC754(1) returns into
 * 0x1F800044, applies main lookup record 0xEF, requests resource 0 through
 * selectActiveWorkSequence and copies the halfword pair 0x801EB7A0 / 0x801EB7A2 into that
 * record's +0x58 and +0x5A; then it clears owner record 0 through
 * clearOwnerRecordFlag40(0), publishes func_800AC754(0), applies main lookup
 * record 0xEE, requests resource 0 and copies the halfword pair 0x801EB688 /
 * 0x801EB68A into that record's +0x58 and +0x5A. Every store through the
 * cursor re-reads the cell, and the two halfword stores of one pair share one
 * loaded base. Every path then runs the shared tail: it calls
 * dispatchSceneHandler(1), raises bit 0x40 of 0x80145FD0 and stores 6 into
 * battleModeState 0x80146255 when g_ScenarioProgress reads 0x14 and 7
 * otherwise. The 0x18-byte frame keeps $ra at 0x10; it takes no arguments and
 * returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupBattleOwnerRecords(void) {
  u8 *record;

  if ((battleStateFlags & 0x2u) == 0) {
    if ((battlePhaseFlagState & 0x1u) == 0) {
      clearOwnerRecordFlag40(2);
      D_1F800044 = func_800AC754(2);
      applyMainLookupRecord(0xF9);
      D_1F800044[0x24] &= 0xFE;
      if ((battlePhaseFlagState & 0x40u) != 0) {
        selectActiveWorkSequence(1);
      } else {
        func_8014D6DC(5, 4);
      }
      D_1F800044[0x2A] = 1;
    }
    clearOwnerRecordFlag40(1);
    D_1F800044 = func_800AC754(1);
    applyMainLookupRecord(0xEF);
    selectActiveWorkSequence(0);
    record = D_1F800044;
    *(u16 *)(record + 0x58) = D_801EB7A0;
    *(u16 *)(record + 0x5A) = D_801EB7A2;
    clearOwnerRecordFlag40(0);
    D_1F800044 = func_800AC754(0);
    applyMainLookupRecord(0xEE);
    selectActiveWorkSequence(0);
    record = D_1F800044;
    *(u16 *)(record + 0x58) = D_801EB688;
    *(u16 *)(record + 0x5A) = D_801EB68A;
  }
  dispatchSceneHandler(1);
  {
    u8 *flags = &D_80145FD0;

    *flags |= 0x40;
  }
  if (g_ScenarioProgress == 0x14u) {
    battleModeState = 6;
  } else {
    battleModeState = 7;
  }
}
