#ifndef BOF3_SCENARIO_SCENA06_STATE_H
#define BOF3_SCENARIO_SCENA06_STATE_H

#include "bof3/bof3.h"

/* @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;
/* @source 0x80146874 @kind unknown */
extern s8 D_80146874;
/* @source 0x80146875 @kind unknown */
extern u8 D_80146875;

void startFrontendSession(void);

/* primary_state is one simple integer constant; the expression result is unused. */
#define SCENA06_RESET_PROGRESS_AND_REQUEST(primary_state) \
    (startFrontendSession(), \
     g_ScenarioProgress = 0, \
     scenarioWindowState = 0, \
     D_80146866 = 0, \
     D_80146867 = 0, \
     D_80146875 = 0, \
     D_80146874 = (primary_state))

/* Arguments are simple integer constants; the expression result is unused. */
#define SCENA06_SET_SUBSTATE_RESET_PROGRESS_AND_REQUEST(substate, primary_state) \
    (startFrontendSession(), \
     D_80146875 = (substate), \
     g_ScenarioProgress = 0, \
     scenarioWindowState = 0, \
     D_80146866 = 0, \
     D_80146867 = 0, \
     D_80146874 = (primary_state))

#endif
