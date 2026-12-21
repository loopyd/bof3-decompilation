#include "bof3/bof3.h"

/* @source 0x80143BB0 @kind data */
extern u8 D_80143BB0;
/* @source 0x80143C40 @kind data */
extern u16 frontModeGateState;
/* @source 0x80144F5A @kind data */
extern u8 D_80144F5A;
/* @source 0x80144F5D @kind data */
extern u8 D_80144F5D;
/* @source 0x80144F5E @kind data */
extern u8 D_80144F5E;
/* @source 0x80145024 @kind data */
extern u8 D_80145024;
/* @source 0x80145EC4 @kind data */
extern s32 sharedPositionXState;
/* @source 0x80145EC8 @kind data */
extern s32 sharedPositionYState;
/* @source 0x80146254 @kind data */
extern u8 D_80146254;
/* @source 0x80146258 @kind data */
extern u16 D_80146258;
/* @source 0x80146864 @kind data */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind data */
extern u8 D_80146866;
/* @source 0x80146867 @kind data */
extern u8 D_80146867;
/* @source 0x8014686C @kind data */
extern u32 D_8014686C;
/* @source 0x80146874 @kind data */
extern u8 D_80146874;
/* @source 0x80146875 @kind data */
extern u8 D_80146875;
/* @source 0x8014832E @kind data */
extern u8 D_8014832E;
/* @source 0x801490A4 @kind data */
extern u16 D_801490A4;

void setFrontLocalMode(u16 arg0); /* @source 0x8014ECAC */
void startFrontendAction(s32 arg0); /* @source 0x80150224 */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 */
s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_8015D404(u32 arg0, s32 arg1);
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void func_8019FA28(u16 arg0, u32 arg1, u32 arg2, u8 arg3);
void func_801BE1B0(u32 arg0);
void func_801BFE34(u32 arg0, u32 arg1, s32 arg2);
void dispatchSceneHandler(u32 arg0); /* @source 0x801C1DF0 */
void func_801C1E3C(u32 arg0);
void func_801C601C(u32 arg0);
void func_801C7A54(s32 arg0);
void statePartySelectionMode(void);

/* @source 0x801F98A4
 * @behavior Overlay primary-state 16 handler reached only indirectly through
 * word 16 of this overlay's thirty-two-word primary handler table at
 * 0x801FD5E8, which callPrimaryRunHandler indexes with the shared primary
 * state byte D_80146874, so no in-image jal targets it. It switches on the
 * shared sub-state byte D_80146875 over one hundred and three values through
 * the overlay-local jump table at 0x801F6DE4 (payload offset 0x1E4); values
 * 7-14, 25, 29, 34, 40, 42-49, 57, 59, 67, 69 and 73-89 fall through to the
 * shared return untouched. The active sub-states run this overlay's
 * front-end, audio-action, selection-slot and context request sequence: they
 * gate on the shared progress byte g_ScenarioProgress, the flag word
 * D_8014686C through testSharedFlagBit, the decision halfword D_801490A4, the
 * gate halfword frontModeGateState and the shared mode and state bytes, and call
 * setFrontLocalMode, startFrontendAction, setSharedFlagBit, releaseFrontendOverlay,
 * func_8015D404, queueFrontendCue, func_8019FA28, func_801BE1B0,
 * func_801BFE34, dispatchSceneHandler, func_801C1E3C, func_801C601C,
 * func_801C7A54 and statePartySelectionMode as the sub-state requires.
 * Several active sub-states contain nested switches on the shared state byte
 * D_80146867 (sixteen-value tables) or the selection slot byte D_80144F5A
 * (seven-value tables), and the slot and context arms select the next action.
 * It takes no arguments, returns nothing, its 0x18-byte frame keeps $ra and
 * $s0, and the pointer locals that span the front-end action calls are
 * D_80143BB0 and g_ScenarioProgress through which the active arms read and
 * write those bytes.
 *
 * Evidence: the address is word 16 (0x801FD628) of the thirty-two-word
 * primary handler table at 0x801FD5E8; no in-image jal targets 0x801F98A4
 * and that table word is its only image reference. The 1906-instruction
 * structure was recovered from the span disassembly and its twenty-two jump
 * tables; the nested
 * switch tables live in the single 0x52C-byte .rodata section at
 * 0x801F6DE4 (103-word top table followed by six- and seven- and
 * sixteen-word tables through 0x801F7310). The primary-state naming follows
 * the exact in-family sibling statePrimary6Steps (0x801F9834 in its own
 * overlay), and the helper call spellings follow the exact in-target
 * siblings stateRequestContext51Phase, stateRequestContext50Phase,
 * stateModeContext4E and stateRequestContext34Phase.
 *
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds 196 jal sites with no data blob; the
 * carve lever is ineligible because 0x801F98A4 is one declared row ending
 * at the next declared entry 0x801FB66C; the clone lever is ineligible
 * because a masked and unmasked twin scan over all 396 extracted payloads
 * under out/binaries found no byte-identical twin for this span.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary16Steps(void) {
  switch (D_80146875) {
  case 0:
  {
    u8 *a801F98DC_progress;
    if (D_801490A4 & 2) {
    a801F98DC_progress = &g_ScenarioProgress;
    if (*a801F98DC_progress == 0x14) {
    *a801F98DC_progress = 0;
    startFrontendAction(0x20);
    D_80143BB0 = 2;
    D_80146875 = 2;
    return;
    }
    *a801F98DC_progress = 0;
    startFrontendAction(0x24);
    D_80143BB0 = 2;
    D_80146875 = 1;
    }
    return;
  }
  case 1:
  {
    u8 *a801F995C_state;
    a801F995C_state = &D_80143BB0;
    if (*a801F995C_state != 2) {
    startFrontendAction(0x20);
    *a801F995C_state = 2;
    D_80146875 = 2;
    }
    return;
  }
  case 2:
  {
    if (D_80143BB0 != 2) {
    if (g_ScenarioProgress == 0x14) {
    D_80146875 = 3;
    return;
    }
    D_80146875 = 4;
    }
    return;
  }
  case 3:
  {
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    return;
  }
  case 4:
  {
    s32 a801F9A18_temp_v1_14;
    a801F9A18_temp_v1_14 = D_80145024 & 0x7F;
    switch (a801F9A18_temp_v1_14) {                           /* irregular */
    case 1:
    D_80146875 = 5;
    return;
    case 2:
    D_80146875 = 6;
    return;
    }
    return;
  }
  case 5:
  {
    switch (D_80144F5D) {
    case 0:
    switch (D_80144F5E) {
    case 1:
    D_80146867 = 1;
    D_80146875 = 0xF;
    break;
    case 5:
    D_80146867 = 2;
    D_80146875 = 0xF;
    break;
    }
    break;
    case 1:
    switch (D_80144F5E) {
    case 0:
    D_80146867 = 3;
    D_80146875 = 0xF;
    break;
    case 5:
    D_80146867 = 4;
    D_80146875 = 0xF;
    break;
    }
    break;
    case 5:
    switch (D_80144F5E) {
    case 0:
    D_80146867 = 5;
    D_80146875 = 0xF;
    break;
    case 1:
    D_80146867 = 6;
    D_80146875 = 0xF;
    break;
    }
    break;
    }
    return;
  }
  case 6:
  {
    switch (D_80144F5D) {
    case 0:
    switch (D_80144F5E) {
    case 1:
    D_80146867 = 0xB;
    D_80146875 = 0xF;
    break;
    case 6:
    D_80146867 = 0xC;
    D_80146875 = 0xF;
    break;
    }
    break;
    case 1:
    switch (D_80144F5E) {
    case 0:
    D_80146867 = 0xD;
    D_80146875 = 0xF;
    break;
    case 6:
    D_80146867 = 0xE;
    D_80146875 = 0xF;
    break;
    }
    break;
    case 6:
    switch (D_80144F5E) {
    case 0:
    D_80146867 = 0xF;
    D_80146875 = 0xF;
    break;
    case 1:
    D_80146867 = 0x10;
    D_80146875 = 0xF;
    break;
    }
    break;
    }
    return;
  }
  case 15:
  {
    startFrontendAction(0x32);
    D_80143BB0 = 2;
    D_80146875 = 0x10;
    return;
  }
  case 16:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0xA;
    D_80146875 = 0x11;
    }
    return;
  }
  case 17:
  {
    u8 *a801F9C78_progress;
    u8 *a801F9C78_next;
    a801F9C78_progress = &g_ScenarioProgress;
    if (a801F9C78_progress[0] == 0xB) {
    D_80146875 = 0x12;
    setSharedFlagBit(D_8014686C, 0x1D);
    func_8015D404(0U, 0);
    D_80146258 |= 8;
    statePartySelectionMode();
    a801F9C78_next = a801F9C78_progress;
    a801F9C78_next++;
    if (a801F9C78_next[0] == 1) {
    a801F9C78_progress[0] = 0;
    a801F9C78_next[0] = 0U;
    switch (D_80146867) {
    case 1:
    case 2:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x87U);
    return;
    case 3:
    case 4:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x88U);
    return;
    case 5:
    case 6:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x89U);
    return;
    }
    } else {
    a801F9C78_progress[0] = 0;
    a801F9C78_next[0] = 0U;
    switch (D_80146867) {
    case 11:
    case 12:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x84U);
    return;
    case 13:
    case 14:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x85U);
    return;
    case 15:
    case 16:
    func_8019FA28(0x4FU, 0x480000U, 0x70000U, 0x86U);
    break;
    }
    }
    }
    return;
  }
  case 18:
  {
    u8 *a801F9DFC_state;
    queueFrontendCue(0x208U);
    switch (D_80146867) {
    case 1:
    case 2:
    case 11:
    case 12:
    a801F9DFC_state = &D_80143BB0;
    if (*a801F9DFC_state != 2) {
    startFrontendAction(0x33);
    *a801F9DFC_state = 2;
    D_80146875 = 0x13;
    }
    break;
    case 3:
    case 4:
    case 13:
    case 14:
    a801F9DFC_state = &D_80143BB0;
    if (*a801F9DFC_state != 2) {
    startFrontendAction(0x34);
    *a801F9DFC_state = 2;
    D_80146875 = 0x13;
    }
    break;
    case 5:
    case 6:
    a801F9DFC_state = &D_80143BB0;
    if (*a801F9DFC_state != 2) {
    startFrontendAction(0x35);
    *a801F9DFC_state = 2;
    D_80146875 = 0x13;
    }
    break;
    case 15:
    case 16:
    a801F9DFC_state = &D_80143BB0;
    if (*a801F9DFC_state != 2) {
    startFrontendAction(0x36);
    *a801F9DFC_state = 2;
    D_80146875 = 0x13;
    }
    break;
    }
    return;
  }
  case 19:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 1;
    D_80146875 = 0x14;
    }
    return;
  }
  case 20:
  {
    if (g_ScenarioProgress == 0xA) {
    D_80146875 = 0x15;
    func_8019FA28(0x4FU, 0x5C0000U, 0x60000U, 0x8EU);
    }
    return;
  }
  case 21:
  {
    if (g_ScenarioProgress == 0x14) {
    D_80146875 = 0x16;
    switch (D_80146867) {
    case 1:
    case 2:
    func_801C1E3C(1U);
    func_801C1E3C(2U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 3:
    case 4:
    func_801C1E3C(2U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 11:
    case 12:
    func_801C1E3C(1U);
    func_801C1E3C(3U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    return;
    case 5:
    case 6:
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 15:
    case 16:
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 13:
    case 14:
    func_801C1E3C(3U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    }
    }
    return;
  }
  case 22:
  {
    if (g_ScenarioProgress == 0x16) {
    switch (D_80144F5A) {
    case 2:
    case 3:
    case 4:
    break;
    case 0:
    startFrontendAction(0x3E);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    break;
    case 1:
    startFrontendAction(0x3F);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    break;
    case 5:
    startFrontendAction(0x40);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    break;
    case 6:
    startFrontendAction(0x41);
    D_80143BB0 = 2;
    D_80146875 = 0x17;
    break;
    }
    }
    return;
  }
  case 23:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0x17;
    D_80146875 = 0x18;
    }
    return;
  }
  case 24:
  {
    if (g_ScenarioProgress == 0x1B) {
    queueFrontendCue(0x209U);
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x12);
    func_801C7A54(0x12);
    D_80146875 = 0x19;
    }
    return;
  }
  case 26:
  {
    func_801BE1B0(0x30U);
    func_801C601C(2U);
    D_80146875 = 0x5A;
    return;
  }
  case 27:
  {
    func_801BE1B0(0x30U);
    g_ScenarioProgress = 0xB;
    D_80146875 = 0x1E;
    setSharedFlagBit(D_8014686C, 0x1E);
    func_8019FA28(0x4FU, 0x5A0000U, 0x28000U, 0x8EU);
    return;
  }
  case 28:
  {
    setFrontLocalMode(4U);
    D_80146875 = 0x46;
    return;
  }
  case 70:
  {
    if (frontModeGateState == 0) {
    D_8014832E = 0;
    D_80146875 = 0x47;
    }
    return;
  }
  case 71:
  {
    D_80146875 = 0x48;
    setSharedFlagBit(D_8014686C, 0x23);
    D_80146258 |= 8;
    switch (D_80146867) {
    case 1:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(2U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9AU);
    return;
    case 2:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(2U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9BU);
    return;
    case 3:
    dispatchSceneHandler(2U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9CU);
    return;
    case 4:
    dispatchSceneHandler(2U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9DU);
    return;
    case 5:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9EU);
    return;
    case 6:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x9FU);
    return;
    case 11:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(3U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x94U);
    return;
    case 12:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(3U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x95U);
    return;
    case 13:
    dispatchSceneHandler(3U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x96U);
    return;
    case 14:
    dispatchSceneHandler(3U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x97U);
    return;
    case 15:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x98U);
    return;
    case 16:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x99U);
    /* fallthrough */
    default:
    return;
    }
    return;
  }
  case 72:
  {
    D_8014832E = 0x1F;
    D_80146875 = 0x32;
    return;
  }
  case 30:
  {
    if (g_ScenarioProgress == 0x14) {
    D_80146875 = 0x1F;
    switch (D_80144F5A) {
    case 2:
    case 3:
    case 4:
    case 5:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 6:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 1:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 0:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    }
    }
    return;
  }
  case 31:
  {
    if (g_ScenarioProgress == 0x16) {
    switch (D_80144F5A) {
    case 0:
    startFrontendAction(0x49);
    D_80143BB0 = 2;
    D_80146875 = 0x20;
    break;
    case 1:
    startFrontendAction(0x4A);
    D_80143BB0 = 2;
    D_80146875 = 0x20;
    break;
    case 2:
    case 3:
    case 4:
    case 5:
    startFrontendAction(0x4B);
    D_80143BB0 = 2;
    D_80146875 = 0x20;
    break;
    case 6:
    startFrontendAction(0x4C);
    D_80143BB0 = 2;
    D_80146875 = 0x20;
    break;
    }
    }
    return;
  }
  case 32:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0x17;
    D_80146875 = 0x21;
    }
    return;
  }
  case 33:
  {
    if (g_ScenarioProgress == 0x1B) {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x13);
    func_801C7A54(0x13);
    D_80146875 = 0x22;
    }
    return;
  }
  case 35:
  {
    func_801BE1B0(0x30U);
    g_ScenarioProgress = 0xC;
    D_80146875 = 0x24;
    setSharedFlagBit(D_8014686C, 0x1F);
    func_8019FA28(0x4FU, 0x5A0000U, 0x80000U, 0x8EU);
    return;
  }
  case 36:
  {
    if (g_ScenarioProgress == 0x14) {
    D_80146875 = 0x25;
    switch (D_80144F5A) {
    case 2:
    case 3:
    case 4:
    case 5:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 6:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 1:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 0:
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    }
    }
    return;
  }
  case 37:
  {
    if (g_ScenarioProgress == 0x16) {
    switch (D_80144F5A) {
    case 0:
    startFrontendAction(0x4D);
    D_80143BB0 = 2;
    D_80146875 = 0x26;
    break;
    case 1:
    startFrontendAction(0x4E);
    D_80143BB0 = 2;
    D_80146875 = 0x26;
    break;
    case 2:
    case 3:
    case 4:
    case 5:
    startFrontendAction(0x4F);
    D_80143BB0 = 2;
    D_80146875 = 0x26;
    break;
    case 6:
    startFrontendAction(0x50);
    D_80143BB0 = 2;
    D_80146875 = 0x26;
    break;
    }
    }
    return;
  }
  case 38:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0x17;
    D_80146875 = 0x27;
    }
    return;
  }
  case 39:
  {
    if (g_ScenarioProgress == 0x1B) {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x14);
    func_801C7A54(0x14);
    D_80146875 = 0x28;
    }
    return;
  }
  case 41:
  {
    setSharedFlagBit(D_8014686C, 0x20);
    setSharedFlagBit(D_8014686C, 0x22);
    D_80146875 = 0x1A;
    return;
  }
  case 50:
  {
    u8 *a801FA6EC_state;
    switch (D_80146867) {
    case 1:
    case 6:
    case 11:
    case 16:
    a801FA6EC_state = &D_80143BB0;
    if (*a801FA6EC_state != 2) {
    startFrontendAction(0x34);
    *a801FA6EC_state = 2;
    D_80146875 = 0x33;
    }
    break;
    case 2:
    case 4:
    a801FA6EC_state = &D_80143BB0;
    if (*a801FA6EC_state != 2) {
    startFrontendAction(0x35);
    *a801FA6EC_state = 2;
    D_80146875 = 0x33;
    }
    break;
    case 3:
    case 5:
    case 13:
    case 15:
    a801FA6EC_state = &D_80143BB0;
    if (*a801FA6EC_state != 2) {
    startFrontendAction(0x33);
    *a801FA6EC_state = 2;
    D_80146875 = 0x33;
    }
    break;
    case 12:
    case 14:
    a801FA6EC_state = &D_80143BB0;
    if (*a801FA6EC_state != 2) {
    startFrontendAction(0x36);
    *a801FA6EC_state = 2;
    D_80146875 = 0x33;
    }
    break;
    }
    return;
  }
  case 51:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 1;
    D_80146875 = 0x34;
    }
    return;
  }
  case 52:
  {
    if (g_ScenarioProgress == 0xA) {
    D_80146875 = 0x35;
    switch (D_80146867) {
    case 1:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(2U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 2:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 3:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(1U);
    func_801C1E3C(2U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 4:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 5:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(2U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 6:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(2U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 11:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(3U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 12:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(4U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 13:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(1U);
    func_801C1E3C(3U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 14:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 15:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(3U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 16:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(3U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    }
    }
    return;
  }
  case 53:
  {
    D_8014832E = 0x1F;
    D_80146875 = 0x36;
    g_ScenarioProgress = 0x14;
    return;
  }
  case 54:
  {
    if (g_ScenarioProgress == 0x16) {
    if (testSharedFlagBit(D_8014686C, 0x1E) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x1F) != 0) {
    switch (D_80144F5A) {
    case 0: startFrontendAction(0x4D); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x4E); D_80143BB0 = 2; break;
    case 2: case 3: case 4: case 5: startFrontendAction(0x4F); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x50); D_80143BB0 = 2; break;
    }
    } else {
    switch (D_80144F5A) {
    case 2: case 3: case 4: break;
    case 0: startFrontendAction(0x49); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x4A); D_80143BB0 = 2; break;
    case 5: startFrontendAction(0x4B); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x4C); D_80143BB0 = 2; break;
    }
    }
    } else {
    switch (D_80144F5A) {
    case 2: case 3: case 4: break;
    case 0: startFrontendAction(0x3E); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x3F); D_80143BB0 = 2; break;
    case 5: startFrontendAction(0x40); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x41); D_80143BB0 = 2; break;
    }
    }
    D_80146875 = 0x37;
    }
    return;
  }
  case 55:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0x17;
    D_80146875 = 0x38;
    }
    return;
  }
  case 56:
  {
    s32 a801FAAF4_var_a0_35;
    if (g_ScenarioProgress == 0x1B) {
    if (testSharedFlagBit(D_8014686C, 0x1E) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x1F) != 0) {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x14);
    a801FAAF4_var_a0_35 = 0x14;
    } else {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x13);
    a801FAAF4_var_a0_35 = 0x13;
    }
    } else {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x12);
    a801FAAF4_var_a0_35 = 0x12;
    }
    func_801C7A54(a801FAAF4_var_a0_35);
    D_80146875 = 0x39;
    }
    return;
  }
  case 58:
  {
    setFrontLocalMode(4U);
    D_80146875 = 0x64;
    return;
  }
  case 100:
  {
    if (frontModeGateState == 0) {
    D_8014832E = 0;
    D_80146875 = 0x65;
    }
    return;
  }
  case 101:
  {
    D_80146875 = 0x66;
    setSharedFlagBit(D_8014686C, 0x24);
    D_80146258 |= 8;
    switch (D_80146867) {
    case 1:
    dispatchSceneHandler(4U);
    dispatchSceneHandler(2U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA6U);
    return;
    case 2:
    dispatchSceneHandler(4U);
    dispatchSceneHandler(1U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA7U);
    return;
    case 3:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(2U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA8U);
    return;
    case 4:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA9U);
    return;
    case 5:
    dispatchSceneHandler(2U);
    dispatchSceneHandler(1U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xAAU);
    return;
    case 6:
    dispatchSceneHandler(2U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xABU);
    return;
    case 11:
    dispatchSceneHandler(4U);
    dispatchSceneHandler(3U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA0U);
    return;
    case 12:
    dispatchSceneHandler(4U);
    dispatchSceneHandler(1U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA1U);
    return;
    case 13:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(3U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA2U);
    return;
    case 14:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA3U);
    return;
    case 15:
    dispatchSceneHandler(1U);
    dispatchSceneHandler(3U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA4U);
    return;
    case 16:
    dispatchSceneHandler(3U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0xA5U);
    /* fallthrough */
    default:
    return;
    }
    return;
  }
  case 102:
  {
    D_8014832E = 0x1F;
    D_80146875 = 0x3C;
    return;
  }
  case 60:
  {
    u8 *a801FAE78_state;
    switch (D_80146867) {
    case 1:
    case 3:
    a801FAE78_state = &D_80143BB0;
    if (*a801FAE78_state != 2) {
    startFrontendAction(0x35);
    *a801FAE78_state = 2;
    D_80146875 = 0x3D;
    }
    break;
    case 2:
    case 5:
    a801FAE78_state = &D_80143BB0;
    if (*a801FAE78_state != 2) {
    startFrontendAction(0x34);
    *a801FAE78_state = 2;
    D_80146875 = 0x3D;
    }
    break;
    case 11:
    case 13:
    a801FAE78_state = &D_80143BB0;
    if (*a801FAE78_state != 2) {
    startFrontendAction(0x36);
    *a801FAE78_state = 2;
    D_80146875 = 0x3D;
    }
    break;
    case 12:
    case 15:
    a801FAE78_state = &D_80143BB0;
    if (*a801FAE78_state != 2) {
    startFrontendAction(0x34);
    *a801FAE78_state = 2;
    D_80146875 = 0x3D;
    }
    break;
    case 4:
    case 6:
    case 14:
    case 16:
    a801FAE78_state = &D_80143BB0;
    if (*a801FAE78_state != 2) {
    startFrontendAction(0x33);
    *a801FAE78_state = 2;
    D_80146875 = 0x3D;
    }
    break;
    }
    return;
  }
  case 61:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 1;
    D_80146875 = 0x3E;
    }
    return;
  }
  case 62:
  {
    if (g_ScenarioProgress == 0xA) {
    D_80146875 = 0x3F;
    switch (D_80146867) {
    case 1:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 2:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(2U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 3:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8CU);
    return;
    case 4:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(1U);
    func_801C1E3C(2U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 5:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(2U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 6:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(2U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 11:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(4U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 12:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(4U);
    func_801C1E3C(3U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 13:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(1U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8DU);
    return;
    case 14:
    setFrontLocalMode(0xDU);
    D_8014832E = 0;
    func_801C1E3C(1U);
    func_801C1E3C(3U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    case 15:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(3U);
    func_801C1E3C(4U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8BU);
    return;
    case 16:
    D_8014832E = 0;
    setFrontLocalMode(0xDU);
    func_801C1E3C(3U);
    func_801C1E3C(1U);
    func_8019FA28(0x4FU, 0xC30000U, 0xE0000U, 0x8AU);
    break;
    }
    }
    return;
  }
  case 63:
  {
    D_8014832E = 0x1F;
    D_80146875 = 0x40;
    g_ScenarioProgress = 0x14;
    return;
  }
  case 64:
  {
    if (g_ScenarioProgress == 0x16) {
    if (testSharedFlagBit(D_8014686C, 0x1E) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x1F) != 0) {
    switch (D_80144F5A) {
    case 0: startFrontendAction(0x4D); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x4E); D_80143BB0 = 2; break;
    case 2: case 3: case 4: case 5: startFrontendAction(0x4F); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x50); D_80143BB0 = 2; break;
    }
    } else {
    switch (D_80144F5A) {
    case 2: case 3: case 4: break;
    case 0: startFrontendAction(0x49); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x4A); D_80143BB0 = 2; break;
    case 5: startFrontendAction(0x4B); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x4C); D_80143BB0 = 2; break;
    }
    }
    } else {
    switch (D_80144F5A) {
    case 2: case 3: case 4: break;
    case 0: startFrontendAction(0x3E); D_80143BB0 = 2; break;
    case 1: startFrontendAction(0x3F); D_80143BB0 = 2; break;
    case 5: startFrontendAction(0x40); D_80143BB0 = 2; break;
    case 6: startFrontendAction(0x41); D_80143BB0 = 2; break;
    }
    }
    D_80146875 = 0x41;
    }
    return;
  }
  case 65:
  {
    if (D_80143BB0 != 2) {
    g_ScenarioProgress = 0x17;
    D_80146875 = 0x42;
    }
    return;
  }
  case 66:
  {
    s32 a801FB390_var_a0_35;
    if (g_ScenarioProgress == 0x1B) {
    if (testSharedFlagBit(D_8014686C, 0x1E) != 0) {
    if (testSharedFlagBit(D_8014686C, 0x1F) != 0) {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x14);
    a801FB390_var_a0_35 = 0x14;
    } else {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x13);
    a801FB390_var_a0_35 = 0x13;
    }
    } else {
    func_801BFE34((u32) sharedPositionXState, (u32) sharedPositionYState, 0x12);
    a801FB390_var_a0_35 = 0x12;
    }
    func_801C7A54(a801FB390_var_a0_35);
    D_80146875 = 0x43;
    }
    return;
  }
  case 68:
  {
    setSharedFlagBit(D_8014686C, 0x25);
    return;
  }
  case 90:
  {
    u8 *a801FB464_progress;
    a801FB464_progress = &g_ScenarioProgress;
    if (*a801FB464_progress == 0x1C) {
    *a801FB464_progress = 0;
    D_80146875 = 0x5B;
    }
    return;
  }
  case 91:
  {
    D_80146875 = 0x5C;
    setSharedFlagBit(D_8014686C, 0x21);
    setFrontLocalMode(0xDU);
    return;
  }
  case 92:
  {
    if (frontModeGateState == 0) {
    D_8014832E = 0;
    D_80146875 = 0x5D;
    }
    return;
  }
  case 93:
  {
    s32 a801FB4E8_state;
    a801FB4E8_state = D_80146867;
    D_80146875 = 0x5E;
    D_80146254 = 0;
    if (a801FB4E8_state != 0) {
    if (a801FB4E8_state < 7) {
    dispatchSceneHandler(1U);
    dispatchSceneHandler(2U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x90U);
    return;
    }
    if (a801FB4E8_state < 0x11) {
    if (a801FB4E8_state >= 0xB) {
    dispatchSceneHandler(1U);
    dispatchSceneHandler(3U);
    dispatchSceneHandler(4U);
    func_8019FA28(0x4FU, 0x480000U, 0x80000U, 0x8FU);
    }
    }
    }
    return;
  }
  case 94:
  {
    D_8014832E = 0x1F;
    D_80146875 = 0x5F;
    return;
  }
  case 95:
  {
    if (g_ScenarioProgress == 9) {
    releaseFrontendOverlay();
    scenarioWindowState = 0;
    D_80146866 = 0;
    D_80146867 = 0;
    D_80146875 = 0;
    D_80146874 = 0;
    setSharedFlagBit(D_8014686C, 0x1E);
    setSharedFlagBit(D_8014686C, 0x1F);
    setSharedFlagBit(D_8014686C, 0x20);
    setSharedFlagBit(D_8014686C, 0x22);
    setSharedFlagBit(D_8014686C, 0x3B);
    D_80146258 ^= 8;
    }
    return;
  }
  }
  return;
}
