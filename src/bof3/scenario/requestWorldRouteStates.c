#include "bof3/bof3.h"

/* Shared route/world halfword of the main executable: the seven arms of this
 * handler each test it with a lui/lhu pair before calling anything.
 * @source 0x80143F00 @kind data
 */
extern u16 D_80143F00;

/* Shared front-end mode halfword of the main executable: the route 0x08 arm
 * rewrites bits 1, 2 and 7 of it in one read-modify-write.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared scenario progress byte of the main executable, read and written by
 * the matched arms.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-RAM byte of the main executable: the route 0x17 arm stores 7 in
 * it.
 * @source 0x80146866 @kind data
 */
extern u8 D_80146866;

/* Shared scenario flag word of the main executable: handed to the flag tester
 * testSharedFlagBit and to the bit-set helper setSharedFlagBit.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;

/* Shared primary scenario state byte of the main executable: the matched arms
 * request the next primary state through it.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;

/* Shared scenario sub-state byte of the main executable: the matched arms arm
 * the next sub-state through it.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

/* Shared flag tester of the main executable: consumes the shared flag word and
 * the bit argument.
 * @source 0x8015B5D4 @kind function
 */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* Shared flag setter of the main executable: consumes the shared flag word and
 * the bit argument.
 * @source 0x8015B580 @kind function
 */
extern void setSharedFlagBit(u32 arg0, s32 arg1);

/* Shared front-end startup helper of the main executable: the arming arms run
 * it before they store their state tuple.
 * @source 0x8015C088 @kind function
 */
extern void startFrontendSession(void);

/* Shared sound-cue helper of the main executable: the route 0x08 arm
 * dispatches cue 0x202 through it.
 * @source 0x8015DF18 @kind function
 */
extern void queueFrontendCue(u16 cue);

/* Shared front selector/context setter of the shared executable, outside this
 * payload: it seeds a context with a selection seed, two context words and a
 * kind.
 * @source 0x8019FA28 @kind function
 */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a,
                                  u32 context_b, u8 context_kind);

/* @source 0x801FDA6C
 * @behavior Overlay position-gated route handler and word 2 (the pointer word
 * at 0x801FE290) of the five-word code-pointer run at 0x801FE288 that holds
 * 0x801F7FC4, 0x801FD444, this address, 0x801FDA64 noopStub and 0x801FE03C
 * callCoordinateLookup; no image jal and no other image word of this payload
 * names the address, so the caller sits outside the overlay. It takes two
 * signed words holding a 16.16 fixed-point position, saves them in $s0 and $s1
 * before any call and returns 1 when it armed the next substate/primary state
 * tuple of a matched route and 0 otherwise. It reads the shared route/world
 * halfword D_80143F00 once per arm and keeps seven arms.
 *
 * Route 0x0A: flag bit 0x1C clear, first word 0x698000 and the second word's
 * high half in 6..7 run startFrontendSession, clear D_80146875 and request primary
 * state 0x14. Route 0x07: flag bit 0x1B clear with any of three position
 * windows - first word 0x10000 or 0x8000 and (u32)(second - 0x130000) <=
 * 0x28000, or (u32)(first - 0x150000) <= 0x18000 and second word 0x10000 or
 * 0x8000, or (u32)(second - 0x180000) <= 0x18000 and first word 0x270000 or
 * 0x278000 - run startFrontendSession and store 0xA in D_80146875 with 0xB in
 * D_80146874. Route 0x08 tests flag bit 6: when clear, first word 0x548000
 * with the second word's high half in 0x1C..0x1D run startFrontendSession, dispatch
 * sound cue 0x202 through queueFrontendCue and request primary state 0x15; when
 * set, flag bit 5 clear with (u32)(first - 0x558000) <= 0x10000 and
 * (u32)(second - 0x1C0000) <= 0x18000 run startFrontendSession, store
 * (D_80146258 ^ 6) & 0xFF7F in D_80146258 and seed resolveFrontSelection(8,
 * 0x340000, 0x178000, 0x83). Route 0x13: flag bit 0x1B set, flag bit 2 clear
 * with (u32)(first - 0x1A0000) <= 0x28000 and (u32)(second - 0x1A0000) <=
 * 0x38000 run startFrontendSession, store 0x1E in g_ScenarioProgress, clear
 * D_80146875 and request primary state 3; otherwise flag bit 2 set, flag bit 3
 * clear, first word 0x160000 and (u32)(second - 0xC0000) <= 0x18000 run
 * startFrontendSession, store 0xA in D_80146875, clear g_ScenarioProgress and request
 * primary state 3. Route 0x17: flag bit 0xA clear with (u32)(second - 0xC8000)
 * <= 0x10000 and (u32)(first - 0x480000) <= 0x18000 run startFrontendSession, clear
 * g_ScenarioProgress, store 7 in D_80146866 and seed
 * resolveFrontSelection(0x17, 0x180000, 0x180000, 0x82). Route 0x16: flag bit
 * 0xC set is required; flag bit 0xD clear with (u32)(second - 0x1F8000) <=
 * 0x8000 and (u32)(first - 0x510000) <= 0x10000 clear g_ScenarioProgress,
 * store 8 in D_80146875 and seed resolveFrontSelection(0x16, 0x58000,
 * 0x140000, 0x80); flag bit 0xD set with flag bit 0xF clear, first word
 * 0x28000 or 0x300000 and (u32)(second - 0x70000) <= 0x18000 run
 * startFrontendSession, clear g_ScenarioProgress, store 0xB in D_80146875 and seed
 * resolveFrontSelection(0x16, 0x450000, 0xB8000, 0x81); flag bit 0xD set,
 * flag bit 0xF set, flag bit 0x12 clear, flag bit 0x10 clear, first word
 * 0x3D0000 and (u32)(second - 0xA0000) <= 0x18000 run startFrontendSession and store
 * 0x12 in D_80146875. Route 0x60: first word 0x10000 or 0x18000 and
 * (u32)(second - 0x110000) <= 0x18000 set flag bit 0x18 of D_8014686C through
 * setSharedFlagBit and still answer 0.
 *
 * Every matched arm answers 1 except the route 0x60 arm, which sets flag bit
 * 0x18 of D_8014686C through setSharedFlagBit and answers 0; every other path
 * answers 0 and writes no cell. The 0x20-byte frame keeps $ra and the two
 * position words in $s0/$s1 across the calls.
 *
 * Name evidence: D_80143F00 is the shared route/world halfword the sibling
 * sources requestPrimaryWorldZone (scena09/00 0x801FC91C) and
 * requestPrimaryWorldZone2 (scena12/00 0x801FC890) gate their world arms on,
 * and those sources of the same five-word entry-record role likewise take the
 * 16.16 position as two signed words and answer 1 when they armed the next
 * primary state.
 *
 * Clone declined: a scan for this 0x5D0-byte span's first 48 bytes over all
 * 398 payloads under out/binaries found 15 other hits and none equal; the
 * thirteen that cover the full 1488 bytes differ from this span in more than
 * 1000 of those bytes (nearest: scena06/00 0x801FD800
 * stateProgressSubstateWorld), so no byte-identical or relocation-different
 * twin exists. Data classification declined: the span
 * opens on its own frame allocation with a sw $ra, ends on jr $ra and holds
 * twenty-six calls, so it is a function rather than a table. Carve declined for
 * the same reason: the row ends exactly at the next declared entry 0x801FE03C
 * and owns its whole prologue and epilogue.
 *
 * Matching note. The route 0x07 arm first measured 311/372 instructions
 * (1488 -> 1480 bytes, first=+0x68[o26/c26]) when its three position windows
 * were one `||` chain, because the compiler kept one bound register live
 * across the second window join; writing the three windows as three gated
 * ifs with the same arm body, which the compiler cross-jumps into the one
 * shared body the original bytes carry, measured 372/372 at 1488 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestWorldRouteStates(s32 arg0, s32 arg1) {
  if (D_80143F00 == 0x0A && testSharedFlagBit(D_8014686C, 0x1C) == 0 &&
      arg0 == 0x698000 && (u32)((arg1 >> 16) - 6) < 2) {
    startFrontendSession();
    D_80146875 = 0;
    D_80146874 = 0x14;
    return 1;
  }
  if (D_80143F00 == 0x07 && testSharedFlagBit(D_8014686C, 0x1B) == 0) {
    if ((arg0 == 0x10000 || arg0 == 0x8000) &&
        (u32)(arg1 - 0x130000) <= 0x28000) {
      startFrontendSession();
      D_80146875 = 0x0A;
      D_80146874 = 0x0B;
      return 1;
    }
    if ((u32)(arg0 - 0x150000) <= 0x18000 &&
        (arg1 == 0x10000 || arg1 == 0x8000)) {
      startFrontendSession();
      D_80146875 = 0x0A;
      D_80146874 = 0x0B;
      return 1;
    }
    if ((u32)(arg1 - 0x180000) <= 0x18000 &&
        (arg0 == 0x270000 || arg0 == 0x278000)) {
      startFrontendSession();
      D_80146875 = 0x0A;
      D_80146874 = 0x0B;
      return 1;
    }
  }
  if (D_80143F00 == 0x08) {
    if (testSharedFlagBit(D_8014686C, 6) == 0) {
      if (arg0 == 0x548000 && (u32)((arg1 >> 16) - 0x1C) < 2) {
        startFrontendSession();
        queueFrontendCue(0x202);
        D_80146874 = 0x15;
        return 1;
      }
    } else if (testSharedFlagBit(D_8014686C, 5) == 0 &&
               (u32)(arg0 - 0x558000) <= 0x10000 &&
               (u32)(arg1 - 0x1C0000) <= 0x18000) {
      startFrontendSession();
      D_80146258 = (D_80146258 ^ 6) & 0xFF7F;
      resolveFrontSelection(8, 0x340000, 0x178000, 0x83);
      return 1;
    }
  }
  if (D_80143F00 == 0x13) {
    if (testSharedFlagBit(D_8014686C, 0x1B) != 0 &&
        testSharedFlagBit(D_8014686C, 2) == 0 &&
        (u32)(arg0 - 0x1A0000) <= 0x28000 &&
        (u32)(arg1 - 0x1A0000) <= 0x38000) {
      startFrontendSession();
      g_ScenarioProgress = 0x1E;
      D_80146875 = 0;
      D_80146874 = 3;
      return 1;
    }
    if (testSharedFlagBit(D_8014686C, 2) != 0 &&
        testSharedFlagBit(D_8014686C, 3) == 0 && arg0 == 0x160000 &&
        (u32)(arg1 - 0xC0000) <= 0x18000) {
      startFrontendSession();
      D_80146875 = 0x0A;
      g_ScenarioProgress = 0;
      D_80146874 = 3;
      return 1;
    }
  }
  if (D_80143F00 == 0x17 && testSharedFlagBit(D_8014686C, 0x0A) == 0 &&
      (u32)(arg1 - 0xC8000) <= 0x10000 &&
      (u32)(arg0 - 0x480000) <= 0x18000) {
    startFrontendSession();
    g_ScenarioProgress = 0;
    D_80146866 = 7;
    resolveFrontSelection(0x17, 0x180000, 0x180000, 0x82);
    return 1;
  }
  if (D_80143F00 == 0x16 && testSharedFlagBit(D_8014686C, 0x0C) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x0D) == 0) {
      if ((u32)(arg1 - 0x1F8000) <= 0x8000 &&
          (u32)(arg0 - 0x510000) <= 0x10000) {
        g_ScenarioProgress = 0;
        D_80146875 = 8;
        resolveFrontSelection(0x16, 0x58000, 0x140000, 0x80);
        return 1;
      }
    } else if (testSharedFlagBit(D_8014686C, 0x0F) == 0) {
      if ((arg0 == 0x28000 || arg0 == 0x300000) &&
          (u32)(arg1 - 0x70000) <= 0x18000) {
        startFrontendSession();
        g_ScenarioProgress = 0;
        D_80146875 = 0x0B;
        resolveFrontSelection(0x16, 0x450000, 0xB8000, 0x81);
        return 1;
      }
    } else if (testSharedFlagBit(D_8014686C, 0x12) == 0 &&
               testSharedFlagBit(D_8014686C, 0x10) == 0 && arg0 == 0x3D0000 &&
               (u32)(arg1 - 0xA0000) <= 0x18000) {
      startFrontendSession();
      D_80146875 = 0x12;
      return 1;
    }
  }
  if (D_80143F00 == 0x60 && (arg0 == 0x10000 || arg0 == 0x18000) &&
      (u32)(arg1 - 0x110000) <= 0x18000) {
    setSharedFlagBit(D_8014686C, 0x18);
  }
  return 0;
}
