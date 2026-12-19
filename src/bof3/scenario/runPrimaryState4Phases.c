#include "bof3/bof3.h"

/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;
/* @source 0x80146874 @kind unknown */
extern u8 D_80146874;
/* @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind unknown */
extern u8 D_80146865;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;
/* @source 0x8014686C @kind unknown */
extern u32 D_8014686C;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80143C40 @kind unknown */
extern u16 D_80143C40;
/* @source 0x8014832E @kind unknown */
extern u8 D_8014832E;
/* @source 0x80149308 @kind unknown */
extern u32 D_80149308;
/* @source 0x8014930C @kind unknown */
extern u32 D_8014930C;
/* @source 0x8014932E @kind unknown */
extern u16 D_8014932E;
/* @source 0x80149332 @kind unknown */
extern u8 D_80149332;
/* @source 0x80145EC8 @kind unknown */
extern u32 D_80145EC8;

void setFrontLocalMode(u16 arg0);
void func_80150224(s32 arg0);
void func_8015B580(u32 arg0, s32 arg1);
void func_8015C058(void);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u32 context_kind);
void func_801BE1B0(u32 arg0);

/* @source 0x801F8B50
 * @behavior Word 4 (0-based) of the 18-word primary state table at
 *           0x801FE3E4, which dispatchPrimaryStateTable indexes with the
 *           shared primary scene state byte D_80146874. It steps the shared
 *           secondary scene state byte D_80146875 through a 32-entry case
 *           table, so every value of that byte at or above 0x20 falls to the
 *           epilogue, as do the unclaimed states 8, 9, 13 to 19 and 23 to 29.
 *           State 0 queues front-end action 0x0D through func_80150224,
 *           latches D_80143BB0 to 2 and arms secondary state 1. State 1,
 *           unless D_80143BB0 already reads 2, runs func_801BE1B0 mode 0 and
 *           arms state 2. State 2, at progress 1, stores 0x350000 in
 *           D_80149308, 0x20 in D_8014932E, arms state 3 and copies
 *           D_80145EC8 into D_8014930C. State 3 arms progress 2 and state 4
 *           while D_80149332 reads zero. State 4, at progress 0x0A, runs
 *           setFrontLocalMode mode 0x0D and arms state 5. State 5, while
 *           D_80143C40 reads zero, clears D_8014832E, queues action 0x1A,
 *           latches D_80143BB0 to 2 and arms state 6. State 6, unless
 *           D_80143BB0 already reads 2, raises D_80146866 to 1, arms state
 *           7, hands D_8014686C and mode 0x0D to func_8015B580 and runs
 *           resolveFrontSelection with 0x5E, 0x330000, 0x210000 and 0x81.
 *           State 7, at progress 0x0D, hands D_8014686C and mode 0x0F to
 *           func_8015B580, releases the overlay with func_8015C058 and
 *           clears D_80146865 to D_80146867 and both scene state bytes.
 *           States 10, 20 and 30 queue action 0x29/0x29/0x13, latch
 *           D_80143BB0 to 2 and respectively arm states 0x0B, 0x15 and 0x1F;
 *           state 11, unless the phase byte already reads 2, runs
 *           func_801BE1B0 mode 2 and arms 0x0C. States 12, 22 and 7 share
 *           a release-clear tail at progress 0x15 and 1 with D_8014686C
 *           handed to func_8015B580 modes 0x0E and 0x10. States 21 and 31
 *           run func_801BE1B0 mode 0 and func_8015C058 on the phase test and
 *           arm states 0x16 and zero with the primary state cleared. The
 *           0x18-byte frame keeps $ra alone, and the 32-word case table sits
 *           in the overlay table data at 0x801F6CFC.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runPrimaryState4Phases(void) {
  switch (D_80146875) {
    case 0:
      func_80150224(0xD);
      D_80143BB0 = 2u;
      D_80146875 = 1u;
      return;

    case 1:
      if (D_80143BB0 == 2u) {
        return;
      }

      func_801BE1B0(0u);
      D_80146875 = 2u;
      return;

    case 2:
      if (g_ScenarioProgress != 1u) {
        return;
      }

      D_80149308 = 0x350000u;
      D_8014932E = 0x20u;
      D_80146875 = 3u;
      D_8014930C = D_80145EC8;
      return;

    case 3:
      if (D_80149332 != 0u) {
        return;
      }

      g_ScenarioProgress = 2u;
      D_80146875 = 4u;
      return;

    case 4:
      if (g_ScenarioProgress != 0xAu) {
        return;
      }

      setFrontLocalMode(0xDu);
      D_80146875 = 5u;
      return;

    case 5:
      if (D_80143C40 != 0u) {
        return;
      }

      D_8014832E = 0u;
      func_80150224(0x1A);
      D_80143BB0 = 2u;
      D_80146875 = 6u;
      return;

    case 6:
      if (D_80143BB0 == 2u) {
        return;
      }

      D_80146866 = 1u;
      D_80146875 = 7u;
      func_8015B580(D_8014686C, 0xD);
      resolveFrontSelection(0x5Eu, 0x330000u, 0x210000u, 0x81u);
      return;

    case 7:
      if (g_ScenarioProgress != 0xDu) {
        return;
      }

      func_8015B580(D_8014686C, 0xF);
      func_8015C058();
      D_80146865 = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 10:
      func_80150224(0x29);
      D_80143BB0 = 2u;
      D_80146875 = 0xBu;
      return;

    case 11:
      if (D_80143BB0 == 2u) {
        return;
      }

      func_801BE1B0(2u);
      D_80146875 = 0xCu;
      return;

    case 12:
      if (g_ScenarioProgress != 0x15u) {
        return;
      }

      func_8015B580(D_8014686C, 0xE);
      func_8015C058();
      D_80146865 = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 20:
      func_80150224(0x29);
      D_80143BB0 = 2u;
      D_80146875 = 0x15u;
      return;

    case 21:
      if (D_80143BB0 == 2u) {
        return;
      }

      func_801BE1B0(0u);
      D_80146875 = 0x16u;
      return;

    case 22:
      if (g_ScenarioProgress != 1u) {
        return;
      }

      func_8015B580(D_8014686C, 0x10);
      func_8015C058();
      D_80146865 = 0u;
      D_80146866 = 0u;
      D_80146867 = 0u;
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    case 30:
      func_80150224(0x13);
      D_80143BB0 = 2u;
      D_80146875 = 0x1Fu;
      return;

    case 31:
      if (D_80143BB0 == 2u) {
        return;
      }

      func_8015C058();
      D_80146875 = 0u;
      D_80146874 = 0u;
      return;

    default:
      return;
  }
}
