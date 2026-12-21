#include "bof3/bof3.h"

extern u8 D_801460FB;
extern u16 D_80146258;
extern u8 g_ScenarioProgress;
extern u8 scenarioWindowState;
extern u8 D_80146866;
extern u8 D_80146867;
extern u32 D_8014686C;
extern u8 D_80146874;
extern u8 D_80146875;
extern u8 D_8014832E;

/* Shared front-end mode request of the main executable. */
void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
/* Shared scenario flag bit-set helper of the main executable. */
void setSharedFlagBit(u32 arg0, s32 arg1);
/* Shared overlay release helper of the main executable. */
void releaseFrontendOverlay(void);
/* Shared front-end cue helper of the main executable. */
s32 func_8015BDA0(s32 arg0, s32 arg1);
/* Shared front-end mode helper of the shared GAME.EMI payload. */
void func_801BE1B0(u32 arg0);
/* Shared front-end helper of the etc/game overlay. */
void dispatchSceneHandler(s32 arg0); /* @source 0x801C1DF0 */
/* Shared front-end effect helper of the shared GAME.EMI payload. */
void func_801C601C(u32 arg0);
/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);

/* @source 0x801FA1F0
 * @behavior Primary state 0x10 handler of the overlay's primary-state table at
 * 0x801FE294. It switches the shared sub-state byte D_80146875 through the
 * twenty-three-word absolute case table at 0x801F6EAC, bounded by sltiu against
 * 0x17, so sub-states 0 through 0x16 select a case and larger values return
 * through the single epilogue. Sub-state 0 stores 1 in D_80146866, advances to
 * 1 and seeds resolveFrontSelection(0x1C, 0x380000, 0x70000, 0x80). Sub-state 1,
 * on progress 1, requests mode 1, arms the effect bank D_8014832E with 0x1F and
 * advances to 2. Sub-state 2, on progress 6, runs func_801C601C(0) and advances
 * to 6. Sub-state 6, on progress 7, stores 1 in D_80146866, advances to 7 and
 * seeds resolveFrontSelection(0x1C, 0x370000, 0x90000, 0x81). Sub-state 7, on
 * progress 9, sets flag 0x15 of D_8014686C and returns D_80146875 and
 * D_80146874 to zero after releasing the overlay. Sub-state 15, when
 * D_801460FB differs from 7, runs func_801BE1B0(2) and advances to 0x10.
 * Sub-state 16, on progress 2, stores 1 in D_80146866, runs
 * dispatchSceneHandler(0), advances to 0x11, sets flag 1 of D_8014686C and seeds
 * resolveFrontSelection(0x1C, 0x280000, 0x70000, 0x83). Sub-state 17, on
 * progress 0x12, raises mode bit 8, runs func_801C601C(1) and advances to 0x12.
 * Sub-state 18, on progress 0x17, advances to 0x13 and clears D_80146867 when
 * func_8015BDA0(0x5A, 2) reports zero. Sub-state 19 increments the unsigned
 * counter D_80146867 and, when it reaches 6, clears it, sets progress 0x18 and
 * advances to 0x14. Sub-state 20, on progress 0x18, advances to 0x15 when
 * func_8015BDA0(0x28, -2) reports zero. Sub-state 21, on progress 0x1A, stores 2
 * in D_80146866, advances to 0x16, toggles mode bit 8 and seeds
 * resolveFrontSelection(0x1C, 0x270000, 0x90000, 0x84). Sub-state 22, on
 * progress 7, clears D_80146866, releases the overlay and clears D_80146875 and
 * D_80146874. It takes no arguments and returns nothing; its 0x18-byte frame
 * keeps only $ra. The span is a complete function with its own prologue and one
 * jr $ra, holds no byte-identical copy in the payload set, and was written
 * directly from the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runCounterGateSubstates(void) {
  switch (D_80146875) {
  case 0:
    D_80146866 = 1;
    D_80146875 = 1;
    resolveFrontSelection(0x1C, 0x380000, 0x70000, 0x80);
    break;
  case 1:
    if (g_ScenarioProgress == 1) {
      setFrontLocalMode(1);
      D_8014832E = 0x1F;
      D_80146875 = 2;
    }
    break;
  case 2:
    if (g_ScenarioProgress == 6) {
      func_801C601C(0);
      D_80146875 = 6;
    }
    break;
  case 3:
  case 4:
  case 5:
    break;
  case 6:
    if (g_ScenarioProgress == 7) {
      D_80146866 = 1;
      D_80146875 = 7;
      resolveFrontSelection(0x1C, 0x370000, 0x90000, 0x81);
    }
    break;
  case 7:
    if (g_ScenarioProgress == 9) {
      setSharedFlagBit(D_8014686C, 0x15);
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  case 8:
  case 9:
  case 10:
  case 11:
  case 12:
  case 13:
  case 14:
    break;
  case 15:
    if (D_801460FB != 7) {
      func_801BE1B0(2);
      D_80146875 = 0x10;
    }
    break;
  case 16:
    if (g_ScenarioProgress == 2) {
      D_80146866 = 1;
      dispatchSceneHandler(0);
      D_80146875 = 0x11;
      setSharedFlagBit(D_8014686C, 1);
      resolveFrontSelection(0x1C, 0x280000, 0x70000, 0x83);
    }
    break;
  case 17:
    if (g_ScenarioProgress == 0x12) {
      D_80146258 |= 8;
      func_801C601C(1);
      D_80146875 = 0x12;
    }
    break;
  case 18:
    if (g_ScenarioProgress == 0x17) {
      if (func_8015BDA0(0x5A, 2) == 0) {
        D_80146875 = 0x13;
        D_80146867 = 0;
      }
    }
    break;
  case 19: {
    u8 *counter = &D_80146867;

    *counter = *counter + 1;
    if (*counter == 6) {
      *counter = 0;
      g_ScenarioProgress = 0x18;
      D_80146875 = 0x14;
    }
    break;
  }
  case 20:
    if (g_ScenarioProgress == 0x18) {
      if (func_8015BDA0(0x28, -2) == 0) {
        D_80146875 = 0x15;
      }
    }
    break;
  case 21:
    if (g_ScenarioProgress == 0x1A) {
      D_80146866 = 2;
      D_80146875 = 0x16;
      D_80146258 ^= 8;
      resolveFrontSelection(0x1C, 0x270000, 0x90000, 0x84);
    }
    break;
  case 22:
    if (g_ScenarioProgress == 7) {
      D_80146866 = 0;
      releaseFrontendOverlay();
      D_80146875 = 0;
      D_80146874 = 0;
    }
    break;
  }
}
