#ifndef EMI_WORLD00_AREA030_05_INTERNAL_H
#define EMI_WORLD00_AREA030_05_INTERNAL_H

#include "bof3/bof3.h"

extern u8 handlerIndex; /* @source 0x800F724C @kind data */
/* Phase byte advanced by the handler at handlerTable[3]; dispatchPhasePanelSetup reads it
 * and dispatches through the same table starting 0x0C bytes past its base. */
extern u8 handlerPhase; /* @source 0x800F724D @kind data */
extern void (*handlerTable[])(void); /* @source 0x800F71F0 @kind table */

/* Local frontend-entry bytes written by the setup entry at 0x800F50B4: an entry
 * flag cleared on entry (0x800F723C), the companion record index returned by
 * func_800F66D4 (0x800F7240), and a mode byte set to 1 (0x800F7244). */
extern u8 frontEntryFlagState; /* @source 0x800F723C @kind unknown */
extern u8 entryRecordIndexState; /* @source 0x800F7240 @kind unknown */
extern u8 frontEntryModeState; /* @source 0x800F7244 @kind unknown */

/* Shared gate halfword outside the AREA030/05 image, read by the phase-1
 * entry restartPhaseOnGate (lhu at 0x800F5110) and by the AREA030 companion target
 * as an AREA030 transition-idle flag. */
extern u16 frontModeGate; /* @source 0x80143C40 @kind unknown */

void callCompanionHandler(void); /* @source 0x800F500C */
void dispatchPhasePanelSetup(void); /* @source 0x800F5048 */
void enterFrontendModePhase(void); /* @source 0x800F50B4 */
void restartPhaseOnGate(void); /* @source 0x800F510C */

/* Companion record scan called by enterFrontendModePhase (jal at 0x800F50D8): walks the
 * 10-byte record at D_801E3134 + 10 * selectionContextKindState and returns the first index
 * holding 0xFF, or 10 when the record is full. Boundary is still unreviewed
 * Splat assembly; the u8 result follows the callee's `andi $v0, $a1, 0xFF`. */
u8 func_800F66D4(void); /* @source 0x800F66D4 */

/* Local setup phases; boundaries are still unreviewed Splat assembly. */
void func_800F606C(s32 arg0);
void func_800F6730(void);
void func_800F5E44(void);

/* Call into BIN/WORLD00/AREA030.EMI#4 at 0x801D9534 from 0x800F5084.
 * Preserve this caller-side declaration; the caller ignores the return value. */
s32 renderFilledInsetPanel(s16 arg0, u16 arg1, s16 arg2, s16 arg3, s32 arg4); /* @source 0x801D9534 */

#endif
