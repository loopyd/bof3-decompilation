#ifndef EMI_SHOP_00_INTERNAL_H
#define EMI_SHOP_00_INTERNAL_H

#include "bof3/context.h"
#include "bof3/core.h"
#include "base/compiler.h"
#include "battle/ability.h"
#include "panel/task.h"
#include "gpu/prim.h"

typedef struct ShopPanelWords {
  u32 w[7];
} ShopPanelWords;

/* One 6-byte entry of the shop selection-cursor geometry table D_801E5BC8:
 * the two halfwords are the position pair forwarded to the flat-line border
 * emitter emitLineRectangleBorder and the flag byte at +4 selects which of
 * the two rectangle size pairs that call passes. The second raw byte at +5 is
 * never read; it sets the stride. */
typedef struct ShopSelectionCell {
  u16 x;
  u16 y;
  u8 unk_04;
  u8 unk_05;
} ShopSelectionCell;

/* One 4-byte entry of the shop icon tile table D_801E5850: the two texture
 * bytes the icon emitter stores at 0xC and 0xD of its sprite packet, and the
 * two palette bytes it folds into the clut word at 0xE, where clutX is the
 * palette column stored scaled by 16 (the emitter shifts it back down by 4) and
 * clutY the palette row offset added to 0x1E0 before being shifted up by 6. */
typedef struct ShopIconTile {
  u8 u;
  u8 v;
  u8 clutX;
  u8 clutY;
} ShopIconTile;

extern PanelTask* shopPanelRoot; /* @source 0x80148648 @kind unknown */

/* Main-RAM byte tested by the sub-step handler confirmPanelExitStep before it clears
 * the halfword cells panelExitHighState/panelExitLowState and arms sub-step 0x14; it has no
 * other reference in this target, is not owned by the shared map and its role
 * is not recovered, so it is kept raw at the original access width (lbu).
 * @source 0x80143BB4 @kind unknown */
extern u8 panelExitGateState;

/* @source 0x80143C40 @kind unknown */
extern volatile u16 frontModeGate;

/* Shared frame-state word of the running executable, owned by the shared map.
 * The flat-line border emitter emitLineRectangleBorder reads it as one
 * 32-bit load and derives its flat colour from bits 1 through 3.
 * @source 0x80143E6C @kind unknown */
extern s32 D_80143E6C;
extern u8 uiWorkHeadState[];
extern u8 uiWorkCursorState;
extern u8 uiWorkRowState;
extern u8 uiOwnerModeState;
extern s16 panelBaseXState;
extern s16 panelBaseYState;
extern u8 selectedBankIndexState;
extern s16 panelCodeState;
extern u8 listPanelModeState;
extern u8 listPanelKindState;
extern u8 listPanelParamState;
extern u8 listPanelStepState;
extern s16 listPanelXState;
extern s16 listPanelYState;
extern u8 listPanelScrollState;
extern u8 listPanelColumnState;
extern u8 listPanelRowState;
extern u8 listPanelSlotState;
extern u8 selectedFieldRecordState;
extern u8 notePanelModeState[];
extern u8 notePanelKindState;
extern u8 notePanelParamState;
extern u8 notePanelRunState;
extern s16 notePanelXState;
extern s16 notePanelYState;
extern u8 selectedNoteEntryState;
/* Shop mode byte the cancel arm of the command-row sub-step handler
 * stepShopCommandSubstep stores 4 into while it steps
 * the UI phase byte D_80148651 back by two. The battle targets view the same
 * address as a mode byte; here only that store is known. Not owned by the
 * shared map and carried by the generated undefined-symbol list, so no
 * target-map row is added.
 * @source 0x801483C3 @kind unknown */
extern u8 battleEffectModeState;
extern u8 shopCommandModeState;
extern u8 commandRowCountState;
extern u8 commandRowPitchState;
extern s16 commandOriginXState;
extern s16 commandOriginYState;
extern u8 commandRowIndexState;
extern u8 commandSelectorFlagState;
extern u8 backupPanelFlagState;
extern u8 backupRowCountState;
extern u8 backupRowOffsetState;
extern u8 backupPanelModeState;
extern u16 backupPanelXState;
extern u16 backupPanelYState;
/* Leading byte of the second 0x24-byte panel record anchored at notePanelModeState; the
 * sub-step handler publishNoteConfirmCancel stores 1 into it as a
 * folded absolute byte, not through the record base.
 * @source 0x8014839C @kind unknown */
extern u8 D_8014839C;
extern u8 noteDetailKindState;
extern u8 noteDetailParamState;
extern u8 bateUiState;
extern s16 panelExtentXState;
extern s16 panelExtentYState;
/* Two byte cells of the note-list selection block written only by the sub-step
 * handler publishNoteConfirmCancel: D_801483A8 takes 0xFF and
 * D_801483A9 stays zero when the handler initializes the panel records, and no
 * other source of this target reads either cell.
 * @source 0x801483A8 @kind unknown */
extern u8 D_801483A8;
/* @source 0x801483A9 @kind unknown */
extern u8 D_801483A9;
extern u8 cursorVisibleFlagState;
extern u8 panelRowCountState;
extern u8 panelColumnCountState;
extern u8 menuRaisedFlagState;

/* Note-list cursor block of the shared front-end UI state, published and
 * stepped by the sub-step handler stepNoteSwapNote.
 * The two halfwords are the list panel's origin: the handler adds 7 to
 * noteOriginXState for the published x cell panelCursorXState and 0x1A plus 13 times the
 * visible row to noteOriginYState for the published y cell panelCursorYState, and the
 * sub-step siblings func_801DF9EC and
 * stepNoteNoteSubstep read or arm the same pair.
 * D_801483CB is the flat cursor index into the 128-slot note bank skillNotesBankTable,
 * D_801483CA the index of the row the panel starts at, and D_801483CD the
 * scroll step the handler arms with 0xF0 (-16) or 0x10
 * (+16) when a move leaves the visible rows. None of the three addresses is
 * owned by the shared map; the generated undefined-symbol list carries them,
 * so no target-map row is added, and their roles are only partly recovered,
 * so they stay address-anchored at the original byte width.
 * @source 0x801483C4 @kind unknown */
extern u16 noteOriginXState;
/* @source 0x801483C6 @kind unknown */
extern u16 noteOriginYState;
/* @source 0x801483CA @kind unknown */
extern u8 D_801483CA;
/* @source 0x801483CB @kind unknown */
extern u8 D_801483CB;
/* @source 0x801483CD @kind unknown */
extern u8 D_801483CD;
/* Pending note-bank slot of the list panel pick-and-swap step: the note-list
 * sub-step handlers func_801DF9EC and
 * stepNoteNoteSubstep arm it with 0xFF when they
 * initialize the panel, stepNoteListCursorThenPickOrSwapNote records the bank
 * index under the cursor in it on the first confirm and exchanges
 * skillNotesBankTable[that index] with skillNotesBankTable[D_801483CB] on the next one before
 * clearing it back to 0xFF, and the cancel arm of that handler reads 0xFF as
 * "nothing recorded". Neither the address nor the role is owned by the shared
 * map; the role is only partly recovered, so it stays address-anchored at the
 * original byte width, and the generated undefined-symbol list carries it, so
 * no target-map row is added.
 * @source 0x801483CC @kind unknown */
extern u8 D_801483CC;
/* Published cursor cells of the same block: cursorVisibleFlagState is the visibility flag
 * the handler arms with 1 and the two halfwords are the cursor position. That
 * handler stores them, and the sub-step siblings func_801DF9EC, func_801DFDF4,
 * stepNoteNoteSubstep,
 * stepSkillHighlightedSkill and
 * func_801E09F4 read or store the same cells;
 * emi/battle/battle/15 writes the halfword pair as a screen coordinate from its
 * menu initializers, which is why the pair is kept as the original halfword
 * width here. Not owned by the shared map; the generated undefined-symbol list
 * carries the addresses, so no target-map row is added.
 * @source 0x80148628 @kind unknown */
extern u16 panelCursorXState;
/* @source 0x8014862A @kind unknown */
extern u16 panelCursorYState;

/* Selected field record and its skill-list entry as handed to the confirm arm
 * of the note-list handler: D_801483A6 selects one of the 164-byte field
 * records of characterRecordTable and D_801483A7 the byte inside that record's +0x7A
 * skill list (the fieldRecordSkillTable view). The sub-step siblings func_801DF9EC,
 * func_801DFDF4, stepNoteNoteSubstep and
 * stepSkillHighlightedSkill step and
 * read the same pair.
 * Neither address is owned by the shared map; the generated undefined-symbol
 * list carries them, so no target-map row is added.
 * @source 0x801483A6 @kind unknown */
extern u8 D_801483A6;
/* @source 0x801483A7 @kind unknown */
extern u8 D_801483A7;

/* Shared pressed-button mask paired with padCancelMaskState in this target's pad
 * tests: the note-list handler takes its confirm arm while the pad state
 * GAME_FRONT_PAD_STATE shares a bit with this mask and its cancel arm while it shares
 * one with padCancelMaskState. Not owned by the shared map; the generated
 * undefined-symbol list carries the address, so no target-map row is added.
 * @source 0x80145AC2 @kind unknown */
extern u16 confirmPadMaskState;

/* Absolute-address globals (byte-width counters/flags). */
/* Shop UI state byte: armed with 1 by the UI-state setters and read only by
 * the overlay entry dispatcher dispatchShopUiState, which indexes the handler
 * table D_801E5144 with it. Role beyond that index is unproven.
 * @source 0x80148650
 * @kind unknown */
extern volatile u8  D_80148650;
/* UI phase byte: reset with the timer on phase changes and stepped (+1/+2)
 * by the phase handlers. Kept raw: the shared map owns this address and
 * emi/etc/game/00 consumes it as D_80148651 (declared non-volatile there too).
 * The plain view is byte-required: the phase step refreshListBackgroundStep's original
 * schedule hoists the phaseTimer re-arm constant above the phase-byte load
 * (li in the branch delay slot); a volatile view makes gcc treat the load as a
 * scheduling barrier and materializes the constant after it instead.
 * @source 0x80148651
 * @kind unknown */
extern u8 D_80148651;
/* Sub-step counter: advanced when phaseTimer wraps and by the step
 * handler, cleared by the UI-state reset. Kept raw (shared-map address).
 * @source 0x80148652
 * @kind unknown */
extern u8 D_80148652;
/* Shop work-block base read at entry by the phase steps commitSlotRowFlag,
 * rollbackSlotRowStep and retreatSlotRowStep: its first byte is the index passed to
 * renderShopPriceList and the byte at +5 is the counter handed to
 * tickPhaseTimerThenAdvanceWorkCounter (read there with lbu and incremented). The phase handler resetFramePhaseStep reads
 * that same +5 byte with a signed byte load (lb), so it views it through an
 * explicit signed pointer; no target-map row exists for the byte itself.
 * Kept raw: the block's field roles are
 * not recovered, and the address is not owned by the shared map.
 * @source 0x80148656
 * @kind unknown */
extern u8 shopWorkBlockState[];
/* Main-RAM byte read twice by the phase step commitSlotRowFlag: as the fifth
 * (stack) argument of renderShopPriceList, loaded zero-extended with lbu,
 * and as the shift amount of the field-record bit that step publishes, loaded
 * signed with lb. No target-map row existed for this address before the lift and its role
 * is not recovered, so it is kept raw at both original access widths.
 * @source 0x8014865D
 * @kind unknown */
extern u8 selectionSlotIndexState;
/* Shop selection cursor of the visible/off-screen id lists: the kind byte
 * selects the list (0 = D_80144F5A, nonzero = D_801E6244) and the byte at
 * +1 is the slot index inside it. The selection swap swapSelectionIds
 * exchanges this cursor pair with the saved pair D_8014865A/selectionSlotIndexState and
 * loads all four cells signed (lb), which is why the three cells below are
 * declared signed; the confirm handler
 * drawSwapSavedSelection writes the 0x7F
 * "no saved slot" sentinel into the saved pair and also reads D_80148658 and
 * D_80148659 zero-extended at two sites. Not owned by the shared map; the
 * generated undefined-symbol list carries the addresses, so no target-map row
 * is added.
 * @source 0x80148658
 * @kind unknown */
extern s8 D_80148658;
/* @source 0x80148659 @kind unknown */
extern s8 D_80148659;
/* @source 0x8014865A @kind unknown */
extern s8 D_8014865A;
/* Work-block byte at +5 of the block shopWorkBlockState, re-armed with 1 by the phase
 * step retreatPanelStripStep when its frame timer wraps and read/incremented by the
 * byte-counter step tickPhaseTimerThenAdvanceWorkCounter, which those steps
 * hand the same address.
 * Written with a folded `sb %lo(chargeArmedState)(at)` in the original, so it is
 * declared as a scalar byte rather than through the shopWorkBlockState array view. Not
 * owned by the shared map; declared locally with a target-map row. The sub-step
 * handler publishNoteConfirmCancel reads it with a signed byte
 * load for its published x offset, so that handler views it through an explicit
 * signed pointer.
 * @source 0x8014865B @kind unknown */
extern u8 chargeArmedState;
/* @source 0x8014865F @kind unknown */
extern volatile u8  shopTransitionCodeState;
/* Main-RAM byte displayed as ten times its value by the sub-step handler
 * emitStripAmountSubstep, which formats the
 * product into the shared text buffer D_80145AD4 with the "%d" string
 * chargeAmountFormatStrings. The sub-step sibling
 * stepChargePriceSubstep scales the same cell the
 * same way and compares the product against the main-RAM value partyMoney
 * before subtracting it from that value, so the scaled cell is the charged
 * amount of the shop screen; what the byte itself counts is not recovered, so it stays
 * address-anchored at the original `lbu` width. Not owned by the shared map;
 * declared locally with a target-map row.
 * @source 0x80148699 @kind unknown */
extern u8 chargeAmountState;
/* Saved-state byte: archived into shopTransitionCodeState by the phase step, then set to
 * the -2 sentinel that forces the next phase. Read as a byte for the archive
 * and as a signed byte for the sentinel test.
 * @source 0x8014865C
 * @kind unknown */
extern s8 D_8014865C;
/* @source 0x80148654
 * @kind bss — per-frame phase timer; decremented each tick, zeroed on phase
 * changes, advances D_80148652 on wrap. */
extern volatile u8  phaseTimer;
/* Byte directly after the frame timer phaseTimer, cleared with the timer by
 * the countdown phase step finishSlotListStep when its countdown wraps. Stored only
 * there (no load in this target), so its role is not recovered; it is the only
 * reference to this address, which the shared map does not own. Declared
 * locally with a target-map row. The same function also reaches the block base
 * byte 0x80148656 through its address (`&slotListEndState + 1`), because the
 * address-keyed map carries only one name per address (shopWorkBlockState is the
 * work-block array view).
 * @source 0x80148655
 * @kind unknown */
extern u8 slotListEndState;
/* @source 0x801490A4
 * @kind unknown */
extern volatile u16 D_801490A4;

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by
 * renderStripSubmitTexture, which calls the selected handler with no
 * arguments (framed jalr) and then draws the panel strip and this panel task's
 * texture. The three pointer entries present in the shipped payload are
 * noopHandler (0x801E2800), retreatPanelField6Neg20 (0x801E2948) and
 * advancePanelField6To16 (0x801E2988); the table ends 0xC bytes in, where the
 * pointer table commandRowStateTable starts.
 * @source 0x801E5DB4
 * @kind table */
extern void (*panelField6HandlerTable[])(void);

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchCommandRowState, which calls the selected handler with no
 * arguments (framed jalr) and then draws the command row at the same task
 * root's x/field-6 coordinates, bytes 0xA/0xB and the constant 0 through
 * drawShopCommandRow. The three pointer entries present in the shipped payload
 * are
 * noopHandler (0x801E2800), retreatPanelField6ToNeg20B (0x801E2A30) and
 * advancePanelField6To38 (0x801E2A70); the table ends 0xC bytes in, where the
 * pointer table moneyPanelStateTable starts.
 * @source 0x801E5DC0
 * @kind table */
extern void (*commandRowStateTable[])(void);

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchMoneyPanelState, which calls the selected handler with no
 * arguments (framed jalr) and then draws the panel at the same task root's
 * x/field-6 coordinates through drawShopMoneyPanel. The three pointer entries
 * present in the shipped payload are noopHandler (0x801E2800),
 * retreatPanelField6ToNeg20C (0x801E2B14) and advancePanelField6To382
 * (0x801E2B54); the table ends 0xC bytes in, where the u16 table taskBorderWidthTable
 * starts.
 * @source 0x801E5DCC
 * @kind table */
extern void (*moneyPanelStateTable[])(void);

/* u16 table read by emitTaskBorderRect with the panel task's byte 0xA as index; the
 * single shipped entry is 0x70.
 * @source 0x801E5DD8
 * @kind table */
extern u16 taskBorderWidthTable[];

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell) read as an unsigned byte
 * and scaled by 4; dispatched by the sibling dispatcher dispatchParameterState, which
 * calls the selected handler with no arguments (framed jalr) and then forwards
 * the same task root's x and field-6 halfwords, the field-record index
 * fieldRecordIndexTable[D_80144F5A[task byte 0xA]], task byte 0xB and task byte 0xC to
 * the field-record panel drawShopParameterPanel. The five pointer entries
 * present in the shipped payload are noopHandler (0x801E2800),
 * retreatPanelXNeg150 (0x801E2C9C), advancePanelXTo17 (0x801E2CDC),
 * retreatPanelField6To62 (0x801E2D1C) and advancePanelFieldStep; the table starts one
 * word past the u16 taskBorderWidthTable and ends where the pointer table equipPanelStateTable
 * starts.
 * @source 0x801E5DDC
 * @kind table */
extern void (*parameterPanelStateTable[])(void);

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchEquipPanelState, which calls the selected handler with no
 * arguments (framed jalr) and then draws the shop panel through
 * drawShopEquipPanel with the same task root's x and field-6 halfwords and the
 * byte
 * fieldRecordIndexTable[D_80144F5A[task byte 0xA]]. The three pointer entries present in
 * the shipped payload are noopHandler (0x801E2800), retreatPanelXNeg1502
 * (0x801E2E30) and advancePanelXTo15 (0x801E2E70); the table ends 0xC bytes
 * in, where the pointer table priceListStateTable starts.
 * @source 0x801E5DF0
 * @kind table */
extern void (*equipPanelStateTable[])(void);

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by
 * dispatchPriceListState, which calls the selected handler with no arguments and then
 * steps the same task through drawShopPriceListPanel. The four entries present
 * in the shipped image are noopHandler, advancePanelXClamp, retreatPanelXTo132
 * and retreatPanelXTo70.
 * @source 0x801E5DFC
 * @kind table */
extern void (*priceListStateTable[])(void);

/* Icon-cell table of the shop price list panel: `lbu`-indexed by the low byte
 * of func_80165E04's result for one row's (kind, index) pair and handed to
 * func_801AEA80 as the cell id of that row's icon. The shipped payload holds
 * thirteen entries followed by three zero bytes, and the identical sixteen
 * bytes repeat at 0x801E5E1C, so only this first copy's span is claimed. The
 * values are cell ids the item-icon renderer accepts; what the repeated block
 * is for is not recovered, so the table stays address anchored.
 * @source 0x801E5E0C @kind table */
extern u8 D_801E5E0C[];

/* Second panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state); dispatched by the sibling dispatcher dispatchPanelState1,
 * which calls the selected handler with no arguments and then forwards the
 * same task root to renderEquipCategoryAvailability. The three pointer entries present in the
 * shipped payload are noopHandler (0x801E2800), advancePanelXClamp2
 * (0x801E3774) and retreatPanelXTo75 (0x801E37B4).
 * @source 0x801E5E2C
 * @kind table */
extern void (*equipCategoryStateTable[])(void);

/* Third panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state); dispatched by the sibling dispatcher dispatchPanelState2,
 * which calls the selected handler with no arguments and then forwards the
 * same task root to the shop panel step renderNoteListPanel. The five pointer
 * entries present in the shipped payload are noopHandler (0x801E2800),
 * advancePanelXClamp3 (0x801E3BF8), retreatPanelXTo150 (0x801E3C38),
 * advancePanelXTo40 (0x801E3C78) and retreatPanelXNeg170 (0x801E3CB8);
 * the payload's code-pointer run continues in the adjacent table below, and
 * each per-panel table starts with the noopHandler idle handler.
 * @source 0x801E5E48
 * @kind table */
extern void (*noteListStateTable[])(void);

/* Fourth panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state); dispatched by the sibling dispatcher dispatchPanelState3,
 * which calls the selected handler with no arguments (framed jalr) and then
 * forwards the same task root to the shop panel step renderFieldSkillPanel. The five
 * pointer entries present in the shipped payload are noopHandler (0x801E2800),
 * advancePanelXClamp4 (0x801E3D4C), retreatPanelXTo1502 (0x801E3D8C),
 * retreatPanelXTo17 (0x801E3DCC) and advancePanelXTo150 (0x801E3E0C).
 * @source 0x801E5E5C
 * @kind table */
extern void (*fieldSkillStateTable[])(void);

/* Panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchFieldListState, which calls the selected handler with no
 * arguments (framed jalr) and then forwards the same task root's x and field-6
 * halfwords, byte 0xA and the constants 0 and 0 to the shop field-list emitter
 * renderPartyMemberBox. The three pointer entries present in the shipped payload are
 * noopHandler (0x801E2800), retreatPanelXNeg1503 (0x801E3EB4) and
 * advancePanelXTo172 (0x801E3EF4); the table ends 0xC bytes in, where the
 * following pointer-free word starts.
 * @source 0x801E5E70
 * @kind table */
extern void (*partyMemberStateTable[])(void);

/* Fifth panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchListBuildState, which calls the selected handler with no
 * arguments (framed jalr) and then forwards the same task root to the shop
 * panel step func_801E45C0. The thirteen pointer entries present in the
 * shipped payload alternate the noopHandler (0x801E2800) idle handler with the
 * shop panel tweens retreatPanelXNeg120, advancePanelXTo100,
 * retreatPanelXTo17B, advancePanelXClamp5, retreatPanelXTo140,
 * advancePanelField6To240, retreatPanelField6To128, advancePanelXClamp6 and
 * retreatPanelXTo210; the table ends where the following pointer-free word
 * starts.
 * @source 0x801E5F14
 * @kind table */
extern void (*listBuildStateTable[])(void);

/* Sixth panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchPanelFrameState, which calls the selected handler with no
 * arguments (framed jalr) and then forwards the same task root to the shop
 * panel emitter drawShopTexturePanel. The nine pointer entries present in the shipped
 * payload are noopHandler (0x801E2800), advancePanelXClamp5 (0x801E438C),
 * retreatPanelXTo140 (0x801E43CC), noopHandler, advancePanelField6To240
 * (0x801E4460), retreatPanelField6To128 (0x801E44A0), noopHandler,
 * advancePanelXClamp6 (0x801E4540) and retreatPanelXTo210 (0x801E4580); the
 * window starts 0x10 bytes into the pointer run declared by listBuildStateTable and
 * ends where the following pointer-free word starts.
 * @source 0x801E5F24
 * @kind table */
extern void (*texturePanelStateTable[])(void);

/* Seventh panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchFieldIconState, which calls the selected handler with no
 * arguments (framed jalr) and then forwards the same task root to the shop
 * panel emitter drawFieldGridPanel. The six pointer entries present in the shipped
 * payload are noopHandler (0x801E2800), advancePanelField6To240 (0x801E4460),
 * retreatPanelField6To128 (0x801E44A0), noopHandler, advancePanelXClamp6
 * (0x801E4540) and retreatPanelXTo210 (0x801E4580); the window starts 0x1C
 * bytes into the pointer run declared by listBuildStateTable and ends where the
 * following pointer-free word starts.
 * @source 0x801E5F30
 * @kind table */
extern void (*fieldGridStateTable[])(void);

/* Eighth panel handler table indexed with the panel task root's state byte
 * (shopPanelRoot->state, the shared panelTaskRoot cell); dispatched by the
 * sibling dispatcher dispatchInkPanelState, which calls the selected handler with no
 * arguments (framed jalr) and then draws the panel at the same task root's
 * x/field-6 coordinates through drawShopInkPanel. The three pointer entries
 * present in the shipped payload are noopHandler (0x801E2800),
 * advancePanelXClamp6 (0x801E4540) and retreatPanelXTo210 (0x801E4580); the
 * window starts 0x28 bytes into the pointer run declared by listBuildStateTable and
 * ends where the following pointer-free word starts.
 * @source 0x801E5F3C
 * @kind table */
extern void (*inkPanelStateTable[])(void);

/* Main-RAM selection state (shared-map addresses). D_80143F02 is the shop
 * entry flag compared with 0x40; D_80143F00 is the world/selection id whose
 * values 0xBC/0x85/0xC1 select the shop phase step.
 * @source 0x80143F02 @kind unknown */
extern u8 D_80143F02;
/* @source 0x80143F00 @kind unknown */
extern u16 D_80143F00;

/* Shared work-context word read with a plain `lw` by the shop phase step
 * publishShopFlagsUnless, which hands it to the
 * shared flag tester testSharedFlagBit as the flag-bank base with the flag index 5.
 * The address is the word immediately before the scenario-state byte
 * scenarioState and lies outside this EMI's payload; emi/scenario/scena00/00,
 * emi/scenario/scena16/00 and emi/world00/area026/13 declare the same word
 * volatile, while the plain view recorded here is the single plain word load
 * this target performs. Not owned by the shared map, and the generated
 * undefined-symbol list carries the address, so no target-map row is added.
 * @source 0x8014686C @kind unknown */
extern u32 D_8014686C;

/* Shared main-RAM state byte read by the shop icon wrapper mapShopIconKind with
 * a signed byte load: when the wrapper's kind byte is 4 and this byte is at
 * least 8, the wrapper substitutes the kind 0xB. The address is the first byte
 * of the emi/etc/game/00 scenario state record (declared there as
 * scenarioState) and lies outside this EMI's payload, so this target declares
 * it locally as a raw signed byte at the original access width; no target-map
 * row existed for it before this lift.
 * @source 0x80146870
 * @kind unknown */
extern s8 scenarioState;

/* Live save-data block (0x10B0 bytes) that the save-data prepare routine
 * prepareSaveDataImage fills from the scenario state and
 * copies into the 0x1E00-byte memory-card image buffer at 0x800C1A00. The save
 * format puts the flag bank exeFlagBank at byte +0x650, the u16 checksum that
 * the routine clears and re-sums at +0x70 and the first party record at +0x90;
 * the shop keeps its save-slot panel record at +0xCA0. Every access is
 * byte-offset arithmetic from this base, so it stays a raw byte array. The
 * address is owned by the shared map, so no target-map row is added.
 * @source 0x801448D8 @kind table */
extern u8 D_801448D8[];

/* Story-progress bytes of the save header, copied to save-data offsets
 * 0x20..0x23 by the prepare routine: the shared scenario-progress byte at
 * 0x80146864 and the three following story bytes. The first is owned by the
 * shared map; the three raw bytes are declared locally and auto-bind by their
 * D_<address> names.
 * @source 0x80146864 @kind unknown */
extern u8 g_ScenarioProgress;
/* @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;
/* @source 0x80146866 @kind unknown */
extern u8 D_80146866;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;

/* Save-header bytes written by the prepare routine, each named separately
 * because the original materializes every address with its own `lui`/`sb`
 * pair instead of indexing one base register: the story bytes at 0x20..0x23,
 * the world-id halfword at +0x24 (frontSeedState), the game-mode record byte at
 * +0x27 (frontKindState), the player position words at +0x28/+0x2C and the
 * cleared checksum halfword at +0x70 (D_80144948).
 * @source 0x801448F8 @kind unknown */
extern u8 D_801448F8;
/* @source 0x801448F9 @kind unknown */
extern u8 D_801448F9;
/* @source 0x801448FA @kind unknown */
extern u8 D_801448FA;
/* @source 0x801448FB @kind unknown */
extern u8 D_801448FB;
/* @source 0x801448FC @kind unknown */
extern u16 frontSeedState;
/* @source 0x801448FF @kind unknown */
extern u8 frontKindState;
/* @source 0x80144900 @kind unknown */
extern u32 frontContextAState;
/* @source 0x80144904 @kind unknown */
extern u32 frontContextBState;
/* @source 0x80144948 @kind unknown */
extern u16 D_80144948;

/* Main-RAM player position words (Q16 tile) published into save-data offsets
 * 0x28/0x2C by the prepare routine.
 * @source 0x80145EC4 @kind unknown */
extern u32 sharedPositionXState;
/* @source 0x80145EC8 @kind unknown */
extern u32 sharedPositionYState;

/* First byte of the main-RAM game-mode record table, copied to save-data
 * offset 0x27 by the prepare routine at the width of the original `lbu`.
 * @source 0x80145E98 @kind table */
extern u8 recordGameModeTable[];

/* Main-RAM block whose nine halfwords the prepare routine copies to save-data
 * offset 0xCBC. The block sits just before the shared text buffer D_80145AD4
 * and its role is not recovered, so it keeps its address name.
 * @source 0x80145AB4 @kind table */
extern u16 markerLayerMaskTable[];

/* u16 checksum cell of the memory-card image: the prepare routine stores the
 * byte-sum over the 0x10B0 live save bytes there after copying them into the
 * image buffer at the bare constant address 0x800C1A00 (the original
 * materializes that base with `lui`/`ori`, i.e. as an integer, while this cell
 * is a map symbol and keeps its own `lui`/`sh` pair).
 * @source 0x800C1A70 @kind unknown */
extern u16 workStepPointerTable;

/* Main-RAM byte that the prepare routine republishes from the shared world-flag
 * halfword D_80146258 (stored as its low byte).
 * @source 0x80145025 @kind unknown */
extern u8 D_80145025;

/* Shared world-flag halfword republished by the prepare routine into
 * D_80145025; owned by the shared map, so no target-map row is added.
 * @source 0x80146258 @kind unknown */
extern u16 D_80146258;

/* Overlay-local panel record table filled by copyPanelRecordState: seven 32-bit words per
 * record (stride 0x1C bytes) taken from byte offset 0xCA0 of the shop state
 * block. Zero-filled in the shipped payload, so the record contents are not
 * observable there.
 * @source 0x801E6098
 * @kind table */
extern ShopPanelWords panelRecordTable[];

/* Overlay-local tail-data bytes shared by the valuePanelSubstepTable phase-step family: the
 * sub-step handler archiveSubstepReset clears panelConfirmGateState and panelCancelFlagState, arms
 * panelVariantState with 0x17 and archives the sub-step count in archivedSubstepState, while the
 * sibling steps armShopValueSubstep/renderShopValueSave read
 * panelVariantState and valuePanelPhaseStep/confirmPanelExitStep read panelCancelFlagState/panelConfirmGateState. All
 * four are zero-filled in the shipped payload, so their roles are not
 * observable there; each is kept as a raw byte at the width of the original
 * access (sb/lbu).
 * @source 0x801E6080 @kind unknown */
extern u8 panelCancelFlagState;
/* @source 0x801E6094 @kind unknown */
extern u8 archivedSubstepState;
/* @source 0x801E60EC @kind unknown */
extern u8 panelVariantState;
/* @source 0x801E6110 @kind unknown */
extern u8 panelConfirmGateState;

/* Overlay-local pair of value variants of the shop value panel: the preceding
 * handler armShopValueSubstep stores the two selectable
 * values into the pair before that panel is drawn, and the sub-step handler
 * renderToggleAcceptCancel cycles the main-RAM value
 * word D_8018E260 between them while the pad state GAME_FRONT_PAD_STATE carries a
 * vertical direction bit. Both are zero-filled in the shipped payload, so their
 * values there are not observable; each is kept as a raw byte at the width of
 * the original access (sb/lbu).
 * @source 0x801E6088 @kind unknown */
extern u8 D_801E6088;
/* @source 0x801E608C @kind unknown */
extern u8 D_801E608C;

/* Overlay-local scan bound of rebuildPanelRecordTable: the bound of that
 * function's inner 0x18-byte-stride table scan, loaded with `lbu` once for the
 * loop entry test and re-loaded at every iteration because the loop body calls
 * runEachOccupiedStep. Zero-filled in the shipped payload, so its value there is not
 * observable; kept as a raw byte at the width of the original load. The
 * address is not owned by the shared map, so this target declares it locally
 * and adds a target-map row.
 * @source 0x801E6078 @kind unknown */
extern u8 saveRecordCountState;

/* Overlay-local entry count of the save-slot collector
 * collectSaveSlotsBlocks: it stores the count returned by the
 * main-exe directory reader readSaveDirectoryEntries there and re-reads it for the loop
 * test of every entry. The list navigation handlers func_801D4E74 and
 * func_801D69E0 step the same byte as the selected row of that list, and the
 * sub-step handler renderShopValueSave clears it once
 * the list has been published. Zero-filled in the shipped payload, so its value
 * there is not observable; kept as a raw byte at the width of the original
 * loads and stores. Not owned by the shared map, so this target declares it
 * locally and adds a target-map row.
 * @source 0x801E6074 @kind unknown */
extern u8 saveSlotCursorState;

/* Overlay-local remaining-capacity byte of the save list: the collector
 * collectSaveSlotsBlocks publishes 0xF minus the blocks used by the
 * BOF3 entries it kept, so a nonzero value means the list has room for one more
 * entry. func_801D4E74 widens its cursor bound by one when this byte is nonzero
 * and saveRecordCountState is not 3, and the sub-step handler
 * renderShopValueSave selects the id 5 instead of 4.
 * Zero-filled in the shipped payload, so its value there is not observable;
 * kept as a raw byte at the width of the original loads and stores. Not owned
 * by the shared map, so this target declares it locally and adds a target-map
 * row.
 * @source 0x801E60FC @kind unknown */
extern u8 saveListCapacityState;

/* Overlay-local byte cleared by the action-2 arm of the sub-step handler
 * renderIdSubstepTimer beside the work-block
 * byte chargeArmedState, and read by no other source of this target, so its role is
 * not recovered; it stays a raw byte at the original store width. Zero-filled
 * in the shipped payload. Not owned by the shared map, and the payload data
 * label already names its own address, so no target-map row is added.
 * @source 0x801E607C @kind unknown */
extern u8 D_801E607C;
/* EMI-local off-screen id list and its count byte: the sub-step handler
 * rebuildShopSlotLists clears the count, then appends the id of every enabled
 * 164-byte field record that the visible list D_80144F5A does not already
 * hold. The selection swap swapSelectionIds indexes the list with the saved
 * slot index and rewrites every entry equal to the saved id. Both cells sit
 * inside this EMI's tail segment, so no undefined or target-map row exists for
 * them; the names are exact address labels.
 * @source 0x801E6244 @kind table */
extern u8 D_801E6244[];
/* @source 0x801E6250 @kind unknown */
extern u8 D_801E6250;

/* EMI-local slot pair lists written by the sub-step handler
 * rebuildShopSlotLists: for slot index i below the visible-list length it sets
 * D_801E6248[2 * i] to 1 and then clears every remaining pair byte up to the
 * third slot to 0, and for every slot the off-screen list D_801E6244 fills it
 * sets the sibling byte D_801E6249[2 * i] to 1. Both are written with `sb` at
 * the two-byte slot stride, so each is declared as a byte array indexed by
 * twice the slot. The pair byte D_801E6254 is re-armed with 0xFF by the same
 * handler and is otherwise only a store target in this target, so its role is
 * not recovered. They sit inside this EMI's tail segment, so no undefined or
 * target-map row exists for them; the names are exact address labels.
 * @source 0x801E6248 @kind table */
extern u8 D_801E6248[];
/* @source 0x801E6249 @kind table */
extern u8 D_801E6249[];
/* @source 0x801E6254 @kind unknown */
extern u8 D_801E6254;

/* Overlay-local kept-entry cursor of the save-slot collector
 * collectSaveSlotsBlocks: it clears this byte before the scan,
 * uses it as the destination index of every kept entry, increments it through
 * its own address, and finally publishes it as saveRecordCountState. Zero-filled in the
 * shipped payload, so its value there is not observable; kept as a raw byte at
 * the width of the original loads and stores. Not owned by the shared map, so
 * this target declares it locally and adds a target-map row.
 * @source 0x801E610C @kind unknown */
extern u8 keptSlotCountState;

/* Overlay-local +0x15 slot byte of the first of the three 0x1C-byte records
 * of the panel record table panelRecordTable: the table's record base is 0x801E6098,
 * so this byte is record 0's slot field at +0x15, and records 1 and 2 hold
 * theirs one and two 0x1C-byte strides further on. rebuildPanelRecordTable
 * clears all three slots to 0xFF through this address (records 2 and 1 through
 * the +0x38/+0x1C offsets, record 0 through the base) and later overwrites the
 * matched record's byte with the index of the table entry it copied, so the
 * field stays a raw byte with an evidenced offset rather than a named member.
 * The address is also the base of the seven-entry 0x38-byte-stride byte table
 * read by func_801D67B0, and it is zero-filled in the shipped payload. Not
 * owned by the shared map; declared locally with a target-map row.
 * @source 0x801E60AD @kind unknown */
extern u8 panelRecordSlotState;

/* The +0x1C and +0x38 slot bytes of the same three-record panel record table,
 * the siblings of the record-0 slot byte panelRecordSlotState: the panel-record rebuild
 * rebuildPanelRecordTable clears all three to 0xFF and the action 5 and 9 arms
 * of the sub-step handler renderIdSubstepTimer
 * re-arm them with 0xFF in the same publish group as the record count. Both are
 * zero-filled in the shipped payload. Not owned by the shared map, and the
 * payload data labels already name their own addresses, so no target-map row is
 * added.
 * @source 0x801E60C9 @kind unknown */
extern u8 D_801E60C9;
/* @source 0x801E60E5 @kind unknown */
extern u8 D_801E60E5;

/* Second overlay-local byte in the tail of this image (zero-filled in the
 * shipped payload); read as the row argument of the value-panel emitter
 * drawShopValuePanel by the phase step valuePanelPhaseStep.
 * @source 0x801E60F8
 * @kind unknown */
extern u8 valuePanelVariantState;

/* This overlay's own flag byte (zero-filled in the shipped payload), cleared
 * by the phase step; read by other shop handlers.
 * @source 0x801E60F0
 * @kind unknown */
extern u8 selectorRowState;

/* Second overlay-local gating byte (zero-filled in the shipped payload), read
 * twice by the phase step selectorPanelPhaseStep: it selects between resetting
 * phaseTimer and arming it with 0x2D when the advanced frame timer reaches 6,
 * and its value also biases the UI phase byte advance at that point.
 * @source 0x801E60F4
 * @kind unknown */
extern u8 selectorCancelState;

/* Overlay-local run of four signed halfwords (eight bytes) that ends where
 * headerSlotIndexState, the slot byte of the shop header row, begins. Zero-filled in the
 * shipped payload, so its contents are not observable there and its role is
 * not recovered. Two handlers walk it with the same 0..3 bound and the same
 * nonzero test: the sub-step handler
 * emitStripRebuildShop indexes it with a signed
 * halfword loop counter and passes that counter to func_8016BB6C, and
 * func_801D62DC indexes it with an unsigned byte counter and passes the same
 * counter. Signed halfword element width is the original's `lh` load at both
 * sites. The D_<address> name binds to its own address, so no target-map row
 * is added.
 * @source 0x801E6100 @kind unknown */
extern s16 D_801E6100[];

/* Second overlay-local byte in the tail of this image (zero-filled in the
 * shipped payload); cleared by the phase-advance handler rebuildListPhaseStep.
 * @source 0x801E6260
 * @kind unknown */
extern u8 listRebuildFlagState;

/* Overlay-local list-head counter read and post-incremented by the shop
 * list/state rebuild rebuildShopListState while it fills shopFieldIndexTable; byte after the
 * listRebuildFlagState flag. Zero-filled in the shipped payload, so its value there is
 * not observable. Not owned by the shared map; declared locally with a
 * target-map row.
 * @source 0x801E6258
 * @kind unknown */
extern u8 fieldIndexCountState;

/* Overlay-local list cursor between the head counter fieldIndexCountState and the list
 * shopFieldIndexTable. The sub-step handler publishNoteConfirmCancel
 * zeroes it and then uses it as the index of the first rebuilt entry it carries
 * into selectedNoteEntryState and D_801483A6, and the sub-step siblings func_801DF9EC and
 * stepNoteNoteSubstep read the same byte; the latter
 * steps it by one with a wrap to fieldIndexCountState - 1 or to zero, so it is the index
 * of the selected entry of that rebuilt list. Zero-filled in the shipped
 * payload, so its shipped value is not observable.
 * @source 0x801E625C
 * @kind unknown */
extern u8 D_801E625C;

/* Overlay-local list of the field-record indices found by the shop list/state
 * rebuild rebuildShopListState, appended at fieldIndexCountState and holding at most the eight
 * indices it scans. Zero-filled in the shipped payload, so the list contents
 * there are not observable. Not owned by the shared map; declared locally with
 * a target-map row.
 * @source 0x801E6264
 * @kind unknown */
extern u8 shopFieldIndexTable[];

/* Shared primitive cursor (PsyQ SDK, owned by the main exe).
 * @source 0x8014598C
 * @kind unknown */
extern u8* g_PrimCursor;

/* Scratchpad work-object pointer cell (the PsyQ scratchpad at 0x1F800000): the
 * shop phase step stateUpRowsTriples
 * points it at the work record it is about to rebuild and then reaches that
 * record through the cell for its resource byte, for the three table words it
 * stores and for the four bytes it clears. The plchar, bmagic and world lifts
 * declare and read the same cell as a byte view of the same object.
 * @source 0x1F800044 @kind data */
extern u8* scratchpadWorkRecordState;

/* Main-RAM table of 0x140-byte work records whose count the byte D_80146254
 * holds. The shop phase step
 * stateUpRowsTriples walks it
 * with a byte index and publishes each record pointer into the scratchpad work
 * cell 0x1F800044, while the plchar, bmagic and world lifts index the same table
 * as workRecordTable[i * 0x140]. Not owned by the shared map; declared locally with a
 * target-map row.
 * @source 0x80145E90 @kind table */
extern u8 workRecordTable[];

/* The same 0x140-byte work-record table read at the byte in each record's +0x79
 * slot. The original materialises this field base on its own (lui of the high
 * half plus the scaled record offset, then lbu of the low half), so the field
 * keeps a separate field-base declaration instead of indexing workRecordTable.
 * The shop phase step
 * stateUpRowsTriples hands
 * that byte to the shared icon-record helper func_801C1254 together with the
 * record index. Not owned by the shared map; declared locally with a target-map
 * row.
 * @source 0x80145F09 @kind table */
extern u8 workRecordField79Table[];

/* Record-count byte of the work table workRecordTable: it takes the result of the
 * shared main-exe mode-slot scanner func_801BDB7C, and the shop phase step
 * stateUpRowsTriples stores
 * that result here before it walks the records while the count is nonzero. The
 * plchar and bmagic lifts and the game00 request handler read the same byte as
 * the walk bound. The shared map config/targets/shared/symbols.txt owns the
 * address, so no target-map row is added here.
 * @source 0x80146254 @kind unknown */
extern u8 D_80146254;

/* Shared main-RAM world-flag halfword whose low three bits carry the per-mode
 * request flags: the game00 request handler clears one bit of it per finished
 * request and the shop phase step
 * stateUpRowsTriples clears
 * the three of them together with a single andi 0xFFF8 before it rebuilds the
 * work records. The shared map config/targets/shared/symbols.txt owns the
 * address, so no target-map row is added here.
 * @source 0x8014625A @kind unknown */
extern u16 D_8014625A;

/* Shared main-RAM position pair (the channel pair of the world dispatch step
 * seedChannelPairAndAdvanceWorkDispatchWorld00Area03004_801DC74C, which seeds
 * 0xF0000 and 0x3C0000 into it): the shop phase step
 * stateUpRowsTriples copies
 * the player position words sharedPositionXState and sharedPositionYState into it right before it
 * resets the overlay through func_80153DE8. primaryPlayerPosition is not owned by the
 * shared map, so this target declares it locally and adds a target-map row,
 * while the shared map config/targets/shared/symbols.txt already binds the
 * second word D_8014930C.
 * @source 0x80149308 @kind unknown */
extern u32 primaryPlayerPosition;
/* @source 0x8014930C @kind unknown */
extern u32 D_8014930C;

/* Shared main-RAM pointer table of the world/scenario records, indexed by the
 * world/selection id D_80143F00: this target's func_801B5C54 takes
 * selectedRecordPointerTable[D_80143F00] as the world record and func_801ACE10 runs the
 * callbacks at its +0x3C word, and the shop phase step
 * stateUpRowsTriples submits
 * the record's first word through func_801A3E50. Not owned by the shared map;
 * declared locally with a target-map row.
 * @source 0x8017F974 @kind table */
extern void* selectedRecordPointerTable[];

/* Overlay-local table of sixteen-byte records holding the three words the shop
 * phase step stateUpRowsTriples
 * copies into a work record's +0x34, +0x38 and +0x3C words. It indexes the table
 * as D_801E537C[group][slot], so each group owns three consecutive records and
 * the fourth word of every record is never read here; the original scales the
 * group index by 0x30 and the slot index by 0x10 separately, which is why the
 * group dimension carries three records. The payload holds the words unmodified
 * (0x003D0000, 0x000E0000 and 0x01000000 in the first record), so they are
 * original data. The address falls inside the rodata blob T_801E5144 that Splat
 * already labels, so that label binds it with no map row.
 * @source 0x801E537C @kind table */
extern u32 D_801E537C[][3][4];

/* Shared main-exe flag-bank bit clear: the shop phase step
 * stateUpRowsTriples passes
 * the save flag bank exeFlagBank and the flag id 0x77, which is the form
 * include/bof3/ui/game00_internal.h records for the same address.
 * @source 0x8015B5A8 */
void clearSharedFlagBit(void* flag_bank, u8 bit_index);
/* Main-exe frontend mode switch (executable space, unlifted) called by the shop
 * phase step with the constant 0; include/bof3/ui/game00_internal.h declares the
 * same one-argument form.
 * @source 0x801C1400 */
void func_801C1400(u32 mode);
/* Main-exe icon-record helper (executable space, unlifted) called once per work
 * record by the shop phase step with that record's byte at +0x79 and the record
 * index, and by the boss and world lifts with a pair of small constants. The byte
 * widths below are the widths this call site passes (lbu of the record byte plus
 * a byte index), not a recovered callee contract.
 * @source 0x801C1254 */
void func_801C1254(u8 arg0, u8 arg1);
/* Main-exe resource request by id, declared the same way by the plchar, boss and
 * world lifts and called by the shop phase step with the work record's byte at
 * +0x08.
 * @source 0x8014D6B8 */
void selectActiveWorkSequence(u32 resource);
/* Shared overlay reset: the shop phase step runs it with no arguments after it
 * publishes the position pair primaryPlayerPosition/D_8014930C, and the world dispatch step
 * seedChannelPairAndAdvanceWorkDispatchWorld00Area03004_801DC74C and the
 * scenario state sequences reset the overlay through it the same way.
 * @source 0x80153DE8 */
void func_80153DE8(void);
/* Main-exe record submitter (executable space, unlifted) called by the shop
 * phase step with the first word of the record that the pointer table selectedRecordPointerTable
 * selects with D_80143F00. No other reference to the address exists in this
 * target, so the role and the width below are the ones this call site shows.
 * @source 0x801A3E50 */
void func_801A3E50(u32 arg0);

/* PsyQ SDK primitive setup helpers called by this target.
 * SetSprt8 / SetSemiTrans are declared by <libgpu.h> (via bof3/psyq.h);
 * appendRenderPrim is a game primitive-append helper (lifted in exe/slus_004_22).
 * @source 0x8014E5A0 */
void appendRenderPrim(u32 ot_index, u32 primitive_size);
void fillFlatRectangle(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
/* Main-exe shaded-panel rectangle helper (executable space, unlifted) called by
 * the shop panel emitter drawEquipPanelTask with the task's x and field-6 halfwords,
 * the fixed 0x8B by 0x9F rectangle size, the low byte of that function's second
 * argument offset by 0xF0 and the main-RAM CLUT-bank byte clutBank as the
 * trailing stack argument. The AREA030 cell drawers and the sisyou00 panel
 * strip emitter submit the same rectangle through this address with the byte
 * global as the trailing argument; the widths below are the widths observed at
 * those reviewed call sites (u16 coordinates, word-size rectangle arguments),
 * not a recovered callee contract.
 * @source 0x801AE3F0 */
void drawFramedTexturedPanel(u16 arg0, u16 arg1, u32 arg2, u32 arg3, u32 arg4,
                   u32 arg5);

/* Main-exe save-directory reader (executable space, unlifted) called by the
 * save-slot collector collectSaveSlotsBlocks with the wildcard
 * pattern saveDirectoryPatternStrings and the 0x10 entry limit: the same call site stores the
 * returned count as a byte into saveSlotCursorState and tests that byte, so the return is
 * read only as a byte here. The record size it fills the table saveSlotEntryTable with
 * is not part of that call site's evidence; the collector's own 0x18 stride is
 * what that table's entry type records. The widths below are the widths observed
 * at that call site, not a recovered callee contract.
 * @source 0x801EFCA8 */
s32 readSaveDirectoryEntries(char* pattern, s32 limit);

/* Main-exe front-end text emitter (executable space, unlifted) that draws the
 * shop header row buffer D_80145AD4 at the alignment and row constants the
 * save-data prepare routine passes. The widths below are the widths observed at
 * that call site, not a recovered callee contract; the address had no
 * prototype in this target before this lift and is bound with a target-map
 * row.
 * @source 0x801EF27C */
void emitShopHeaderRow(s32 arg0, s32 arg1, u8* arg2);

extern const char upperOptionLabelStrings[];
extern const char brightenGreenWrapPrimitives[];

/* "%6dZ" string the shop price list panel formats one row's scaled value with
 * into the shared text buffer D_80145AD4: six-digit right alignment closed by
 * the Z currency mark. The address sits in the payload's leading header blob,
 * so its generated undefined-symbol row carries it (no target-map row).
 * @source 0x801D0E88 @kind data */
extern const char D_801D0E88[];

/* Shop parameter panel of this EMI, lifted at src/bof3/ui/
 * drawShopParameterPanel.c; the sibling dispatcher dispatchParameterState calls it with
 * the panel task's x and field-6 halfwords, the field-record index
 * fieldRecordIndexTable[D_80144F5A[task byte 0xA]], task byte 0xB and task byte 0xC. Its
 * body reads both halfwords through 16-bit sign extensions (coordinate
 * arithmetic), masks the third argument to a byte and scales it by the
 * 164-byte record stride of the field table at characterRecordTable, groups the fourth
 * argument's low byte with a 13-slot jump table and reads the fifth from the
 * stack as a byte. The widths below are the widths observed at that call site
 * (lhu/lbu arguments, the fifth stored with a full word store), not a
 * recovered callee contract.
 * @source 0x801DB9F0 */
void drawShopParameterPanel(u16 x, u16 y, u8 index, u8 mode, u8 arg4);
void renderPanelBacking(s16 arg0, s16 arg1, s32 arg2, s32 arg3);
/* Shop icon sprite emitter of this EMI (lifted: src/bof3/ui/
 * emitShopIconSprite.c); the wrapper mapShopIconKind calls it with two
 * coordinates, an icon kind byte and a mode byte. It stores both coordinates as
 * sprite halfwords, masks the kind byte to a byte, scales it by 4 and indexes
 * the 4-byte-stride icon tile table D_801E5850 with it, picks the draw-mode
 * texture page from GetGraphType and the sprite color from the mode byte's low
 * byte (0 -> 0x80, 1 -> 0x30, otherwise 0x40/0x40/0x80). The call site widens
 * all four arguments with andi 0xFFFF/0xFFFF/0xFF/0xFF, so the widths below are
 * the widths observed at that call site, not a recovered callee contract.
 * @source 0x801D8FC0 */
void emitShopIconSprite(s32 x, s32 y, s32 kind, s32 mode);
/* Equipment-slot block of this EMI, lifted at src/bof3/ui/
 * renderEquipSlotRows.c: it paints the inset backing rectangle at
 * (x+2, y+0x44) with the size 0x87 by 0x58 and the shade 0xF1, then draws the
 * six equipped slots of the 164-byte field record the index byte selects and
 * submits the six palette cells that label them. drawEquipPanelTask calls it with
 * the task x and field-6 halfwords, the leading byte of the 0x140-byte record
 * characterIndexTable selected by task byte 0xC and the low byte of that function
 * second argument.
 * @source 0x801D95F4 */
void renderEquipSlotRows(u16 x, u16 y, u8 index, u8 flag);
/* Shop row emitter in this EMI (unlifted) called by drawEquipPanelTask with the same
 * arguments as renderEquipSlotRows: the task's x and field-6
 * halfwords, the leading
 * byte of the 0x140-byte record characterIndexTable selected by task byte 0xC and the
 * low byte of that function's second argument. Its body adds 2 to both
 * coordinates through 16-bit sign extensions and masks the fourth argument to
 * a byte before turning it into a 7-or-0 offset; the widths below are the
 * widths observed at that call site (lhu/lbu arguments), not a recovered
 * callee contract.
 * @source 0x801D9254 */
void func_801D9254(u16 arg0, u16 arg1, u8 arg2, u8 arg3);
/* Shop equipment panel of this EMI (lifted: src/bof3/ui/
 * drawShopEquipPanel.c): the sibling dispatcher dispatchEquipPanelState draws the panel
 * through it with the panel task root's x and field-6 halfwords and the
 * main-RAM byte fieldRecordIndexTable[D_80144F5A[task byte 0xA]], which selects one of the
 * eight 164-byte field records of characterRecordTable. The body draws the panel backing
 * with the size pair 9/10, one 16x16 icon, the EQUIP caption D_801E583C and the
 * six equipped-item icon cells of that record (weapon for record byte 0x0E,
 * armor for 0x0F..0x11, accessory for 0x12..0x13). The first two arguments are
 * 16-bit because the only call site loads them with `lh`/`lh` and the body
 * narrows them to 16 bits at every use; the third is loaded with `lbu` and
 * masked to a byte.
 * @source 0x801D8A0C */
void drawShopEquipPanel(s16 x, s16 y, u8 index);
/* Main-exe equipment-icon cell helper called once per equipped-item slot by
 * drawShopEquipPanel with the cell anchor, the slot id byte of D_801E5834 and
 * the constant 0. The call site zero-extends both coordinates (andi 0xFFFF) and
 * leaves the id byte zero-extended by its `lbu` load, so the widths below are
 * the widths observed at that call site, not a recovered callee contract.
 * @source 0x801AEA80 */
void func_801AEA80(u16 arg0, u16 arg1, u8 arg2, s32 arg3);
/* Main-exe equipment-record mask query called by drawShopEquipPanel with one of
 * the six item-record pointers it selected; the caller masks the result with
 * 0xFF and hands it to drawEncodedTextAt as that call's third argument, so the
 * return is declared word-wide (the caller-side narrowing of a byte result) and
 * the argument stays the record address it receives.
 * @source 0x801AF20C */
u32 func_801AF20C(const void* arg0);
/* Flat-line rectangle border emitter (lifted: src/bof3/ui/
 * emitLineRectangleBorder.c): draws the open three-point line (x+4, y) to
 * (x, y+4) to (x, y+h-1) with SetLineF3 and the closed four-corner border with
 * SetLineF4, both with a per-channel colour taken from the low three bits of
 * the channel mask. The first two arguments are 16-bit position coordinates
 * and the third and fourth are the rectangle width and height; the fifth and
 * sixth are read from the stack slots with lbu, so they stay byte parameters.
 * @source 0x801D8E2C */
void emitLineRectangleBorder(u16 x, u16 y, u16 w, u16 h, u8 colorEnable, u8 mask);
/* Field-record rebuild helper of this target (lifted: src/bof3/ui/
 * rebuildFieldRecordSlots.c); rebuildFieldRecordsStep calls it once with the constant 0
 * when the global gate halfword frontModeGate is clear, and the sub-step handler
 * emitStripRebuildShop calls it with the constant 1.
 * It walks the eight 0xA4-byte records at characterRecordTable, clearing each record's
 * +0x19 bit-mask byte and restoring its +0x14/+0x16 halfwords from the
 * +0x1C/+0x1E pair around the rebuildFieldRecord rebuild, and resets +0x1A and
 * copies +0x2A into +0x18 for each record when its argument is nonzero. The
 * width below is the width observed at those call sites.
 * @source 0x801D68D0 */
void rebuildFieldRecordSlots(u8 arg0);
/* Shop slot price list of this EMI (lifted: src/bof3/ui/
 * renderShopPriceList.c) called by the sibling phase steps
 * finishSlotListStep/setupSlotListStep/commitSlotRowFlag/rollbackSlotRowStep/retreatSlotRowStep and by
 * the confirm step drawListChargeConfirm with the work-block
 * index byte shopWorkBlockState[0], the panel origin (0x98, 0x3F), a flag byte and a
 * selected row byte as the fifth (stack) argument. It draws the eight-row item
 * list panel: the shaded backing and frame at that origin, then per slot the
 * icon handle resolveTextHandle(row + 0xDE) and the amount ten times the +6 byte of
 * the field record characterIndexTable[arg0 * 0x140] selects, shaded 7 when the
 * main-RAM value partyMoney is below that amount or the record's +0x19 mask
 * byte fieldSlotMaskTable is nonzero, and marked 2 on its own bit and on the selected
 * row. Its body stores both halfword arguments from their zero-extended 16-bit
 * forms (andi 0xFFFF), masks the fourth and fifth arguments to bytes and reads
 * the fifth from the stack with lbu.
 * @source 0x801D7E1C */
void renderShopPriceList(u8 arg0, u16 arg1, u16 arg2, u8 arg3, u8 arg4);
/* Shop slot-list builder in this EMI (lifted partial:
 * src/bof3/ui/buildSlotList.c) called by the sibling phase steps
 * commitSlotRowFlag/rollbackSlotRowStep/retreatSlotRowStep with the constant 0; its body
 * masks the argument with andi 0xFF, so the parameter is a byte.
 * @source 0x801D8050 */
void buildSlotList(u8 arg0);
/* Save-slot list rebuild of this EMI (lifted: src/bof3/ui/
 * collectSaveSlotsBlocks.c) called by the sub-step handler
 * renderShopValueSave with no arguments: it refills the
 * 0x18-byte entry table saveSlotEntryTable from the main-exe save-directory reader and
 * republishes the used-block total into saveListCapacityState and the kept-entry count into
 * saveRecordCountState.
 * @source 0x801D6F00 */
void collectSaveSlotsBlocks(void);
/* Panel record rebuild of this EMI (lifted: src/bof3/ui/
 * rebuildPanelRecordTable.c) called by the sub-step handler
 * renderShopValueSave with no arguments: it clears the
 * three 0x1C-byte panel records of panelRecordTable and fills each from the entry of
 * saveSlotEntryTable its +0x11 byte selects.
 * @source 0x801D7208 */
void rebuildPanelRecordTable(void);
/* Shop byte-counter step in this EMI (lifted: src/bof3/ui/
 * tickPhaseTimerThenAdvanceWorkCounter.c) called by the sibling phase steps
 * commitSlotRowFlag/rollbackSlotRowStep/retreatSlotRowStep with the address of the work-block
 * byte chargeArmedState and a limit byte: it reads that byte with lbu, submits the
 * texture row 0x1C at row 0x14 through drawEncodedTextAt with resolveTextHandle(byte +
 * 0x63) as the fifth argument, counts phaseTimer down, re-arms the timer with
 * 0x3C once the countdown reaches zero or the pad state GAME_FRONT_PAD_STATE is nonzero,
 * increments the byte and reports whether it now equals the limit by returning
 * 0 or 1 in a full word. The return is declared word-wide because the callers
 * mask it explicitly with andi 0xFF.
 * @source 0x801D81B4 */
u32 tickPhaseTimerThenAdvanceWorkCounter(u8* arg0, u8 arg1);
/* Literal variant of the byte-counter step above (lifted: src/bof3/ui/
 * tickPhaseTimerCounter.c): it reads the counter byte through
 * its pointer argument, submits the texture row 0x1C at row 0x16 through
 * drawEncodedTextAt with resolveTextHandle(byte + 0x85) as the fifth argument, counts
 * phaseTimer down, re-arms the timer with 0xA once the countdown reaches zero
 * or the pad state GAME_FRONT_PAD_STATE is nonzero, increments the byte and reports
 * whether it now equals the limit by returning 0 or 1 in a full word. No
 * assembled call site and no payload pointer names this entry, so the widths
 * below are the ones its body shows.
 * @source 0x801D66F8 */
u32 tickPhaseTimerCounter(u8* arg0, u8 arg1);
void drawIconSpriteAt(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
/* Main-exe byte-result query called by this target's shop list/state rebuild
 * rebuildShopListState, by the command row emitter drawShopCommandRow and by the
 * unlifted handler func_801DF9EC
 * with the constant 0xF in `$a0`; every reviewed call site masks the result
 * with `andi v0,v0,0xFF` before testing it, so the return is declared
 * word-wide (the caller-side extension of a byte result) and the single
 * argument word-wide. The width below is the width observed at those call
 * sites, not a recovered callee contract.
 * @source 0x80166140 */
u32 querySharedSelector(u32 arg0);
/* Main-exe field-record rebuild helper called by the phase step commitSlotRowFlag
 * with the address of the 164-byte field record it just updated, and by this
 * target's rebuildFieldRecordSlots while it walks the same table. The same
 * address is declared as rebuildFieldRecord(volatile void*) by emi/etc/game/00 and
 * as rebuildFieldRecord(u32) by emi/battle/battle/03; the width below is the
 * address form observed at this call site, not a recovered callee contract.
 * @source 0x80164A44 */
void rebuildFieldRecord(void* arg0);
/* Main-exe field request submitted twice per record by this target's
 * rebuildFieldRecordSlots: the record index is the first argument, the request
 * constant is 0xA0 for the call before the record rebuild through
 * rebuildFieldRecord and 0x2000 for the call after it, and the third argument is the
 * constant 0. Both call sites drop the result. The address has no other
 * reference in this target and no reviewed callee contract exists, so the
 * widths below are the widths those call sites show.
 * @source 0x801656EC */
void func_801656EC(u8 arg0, s32 arg1, s32 arg2);
/* Main-exe slot setter called by this target's stateFieldSlotValue
 * (src/bof3/ui/stateFieldSlotValue.c) with the helper group of the slot it
 * is about to write, the new byte value, 1 and 0, and by emi/world00/area030/04
 * with the same (group, value, 1, 0) shape; every reviewed call site drops the
 * result, so the widths below are the widths observed at those call sites, not
 * a recovered callee contract.
 * @source 0x801665A0 */
u8 setSlotGroupValue(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* Main-exe gate called by this target's stateFieldSlotValue with the same
 * helper group it just passed to setSlotGroupValue and the record byte that the
 * store has not replaced yet; the result is discarded here, and the reviewed
 * call sites of func_801D3A24 test only its low byte, so the widths below are
 * the widths observed at those call sites, not a recovered callee contract.
 * @source 0x801650B4 */
u8 addGroupedEntryQuantity(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* Main-exe per-entry helper called by the two handlers that walk the four
 * halfwords D_801E6100: emitStripRebuildShop passes
 * the constant 0 and its signed halfword loop counter, and func_801D62DC
 * passes the constant 0 and its byte counter, both as bare `addiu a0,zero,0`
 * plus an already-materialized second argument. Neither call site masks the
 * second argument to a byte, so the widths below are the widths observed at
 * those call sites, not a recovered callee contract.
 * @source 0x8016BB6C */
void func_8016BB6C(s32 arg0, s32 arg1);
/* Main-exe per-row flag getter read by the sub-step handler
 * renderStripTimerExpiry with the constant 0 and
 * its signed halfword row counter, and stored into the four halfwords
 * D_801E6100. Its main-EXE body sign-extends both arguments, loads the pointer
 * of the row group from the word table at 0x80190308 indexed by the first
 * argument, adds 172 times the second argument, and returns the byte at
 * +0x2B of that row, so the value is one row flag zero-extended into `$v0` by
 * the closing `lbu`. The reviewed call site stores it narrowed to 16 bits and
 * tests only the low halfword, so the widths below are the widths observed at
 * that call site, not a recovered callee contract.
 * @source 0x8016B344 */
s16 func_8016B344(s32 arg0, s32 arg1);
/* Main-exe per-row setup helper called by the same handler as the getter
 * above, with the constant 0 and the row index of every nonzero flag. Its
 * main-EXE body sign-extends both arguments and hands them to 0x8016B868,
 * which reaches the same 172-byte row of the same pointer table, submits the
 * row's +0x78/+0x7A pair through 0x80172F10 and clears bits 1 and 3 of the
 * word at +0x90. The reviewed call site drops the result, so the widths below
 * are the widths observed at that call site, not a recovered callee contract.
 * @source 0x8016B968 */
void func_8016B968(s32 arg0, s32 arg1);
u32 resolveTextHandle(u32 arg0);
/* Main-exe icon-record helper called by this target's sub-step handler
 * emitStripAmountSubstep with the constants 0
 * and 8 and the address of the text buffer it has just formatted, and by
 * emi/etc/sisyou/00 (func_801D1444) with the constants 0 and 8 and the texture
 * handle returned by resolveTextHandle. Both reviewed call sites pass a full word
 * in the third argument register and drop the result, so the widths below are
 * the widths observed at those call sites, not a recovered callee contract.
 * @source 0x8016620C */
void func_8016620C(u32 arg0, u32 arg1, u32 arg2);
/* Main-exe cue dispatcher called by this target's phase steps with a single
 * word cue id: retreatPanelStripStep passes 0xD1,
 * emitStripRebuildShop passes 0xD5 and confirmPanelExitStep
 * passes 0xD0, always as a bare `addiu a0,zero,K`.
 * All three call sites drop the result, and the id range sits next to the cue
 * ids handed to queueFrontendCue, so the width below is the width observed at
 * those call sites, not a recovered callee contract.
 * @source 0x80150284 */
void playMainCue(u32 arg0);
/* Byte-pair swap of this EMI (lifted: src/bof3/ui/swapSelectionIdSlot.c) called by the
 * selection swap swapSelectionIds with two addresses inside the id list its
 * kind byte selects; it exchanges the two bytes in place.
 * @source 0x801DF464 */
void swapSelectionIdSlot(u8* arg0, u8* arg1);
void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2, const void* arg3);
void drawCursorMarker(u16 arg0, u16 arg1, s32 arg2);
void func_801636A0(u32 arg0, u32 arg1);

/* Main-exe frontend-transition predicate polled by the shop UI phase handlers
 * tickPhaseTimerSubstep (0x801D43F0) and its byte-identical phase
 * twin tickPhaseTimerPhase (0x801D65EC) once the frame timer
 * phaseTimer has expired. Its body in the main EXE is one signed byte load and compare,
 * `return *(s8*)0x8014682D < 1`, so it reports nonzero while the signed
 * counter at 0x8014682D reads zero or below; the call site masks the result
 * with `andi v0,v0,0xFF` before branching. The width below is the
 * caller-side width, and emi/etc/commu00/00 declares the same address as
 * u32 func_80163EA0(void).
 * @source 0x80163EA0 */
u32 func_80163EA0(void);

/* Main-exe frontend-local mode setter (lifted as setFrontLocalMode in
 * src/bof3/ui/setFrontLocalMode.c) called by the shop sub-step handler
 * tickPhaseTimerSubstep with the bare constant 1 after it
 * advances the UI sub-step byte D_80148652, and by the phase-step twin
 * tickPhaseTimerPhase (0x801D65EC) with the same constant after
 * it advances the UI phase byte D_80148651; the result is dropped at both
 * sites. The lifted EXE source stores `mode & 0xFF` into the frontend-local
 * mode halfword at 0x80143C90 and installs callback slot 2, both only while
 * 0x80143C40 is clear; the width below is the width of that lifted source.
 * @source 0x8014ECAC */
void setFrontLocalMode(u16 local_mode);

/* Main-exe direction decoder called by this target's note-list sub-step
 * handlers with the pad state GAME_FRONT_PAD_STATE masked by 0x500C and by 0xF000, and by
 * the sisyou/00 selector handlers func_801D0DD4 and func_801D10AC with their own
 * pad masks;
 * the reviewed sisyou/00 call sites declare it s32 decodePadDirection(u32) and test
 * the returned word's 0x1000 and 0x4000 bits, so the widths below are those
 * call-site widths, not a recovered callee contract.
 * @source 0x8014E640 */
s32 decodePadDirection(u32 arg0);

/* Main-exe sound cue dispatcher (lifted in src/bof3/audio/dispatchSoundCue.c)
 * called by the shop sub-step handlers initShopUiSubstep and
 * emitStripAmountSubstep with the cue id 0x102.
 * The battle, scenario and world targets declare this address as
 * queueFrontendCue(u16), so the width below is that reviewed call-site width.
 * @source 0x8015DF18 */
void queueFrontendCue(u16 arg0);

/* Main-exe ability hand-off called by the note-list sub-step handler
 * stepSkillHighlightedSkill with the
 * highlighted slot's ability id, the constant 0 and the flags 1 and 0; the
 * reviewed declaration in include/bof3/ui/game00_internal.h states the widths
 * and roles (ability id, character id, two flags), and the call site drops the
 * result, so the width below is that reviewed call-site width.
 * @source 0x801651DC */
void checkAbilityGrant(s32 ability_id, s32 character_id, s32 arg2, s32 arg3);

/* Main-exe front-end frame slice starter called by the phase handler
 * tickTimerBeginFrame when the per-frame phase timer phaseTimer wraps
 * to zero; the call site sets no argument registers and drops the result, and
 * the reviewed declaration in include/bof3/ui/game00_internal.h states that it
 * begins one shared front-end frame/update slice, so it is argument- and
 * return-free.
 * @source 0x80158E50 */
void func_80158E50(void);

/* Main-exe mode-slot scanner called by this target's buildSlotList with the
 * constant 0 as the only argument and used as the slot-loop bound after its
 * byte result is masked (the call site emits `andi v0,v0,0xFF` after the jal,
 * the caller-side extension of a byte return). The same address is lifted as
 * findModeFreeSlot(u8 mode) by emi/etc/game/00, which scans a mode-indexed
 * table for the 0xFF sentinel; the byte width below is the width observed at
 * this call site, not a recovered callee contract.
 * @source 0x801BDB7C */
u8 func_801BDB7C(u8 arg0);

/* Shop money panel drawer of this EMI (lifted in
 * src/bof3/ui/drawShopMoneyPanel.c); the sibling dispatcher dispatchMoneyPanelState and
 * the shop phase and sub-step handlers draw the panel through it with the panel
 * origin, the constant 0 and the main-RAM value partyMoney. Both task arguments
 * arrive loaded with `lhu` (the u16 fields at the observed call sites) and the
 * body uses them at the u16 and s16 widths its own rectangle, text and row
 * arithmetic requires, so they stay u16. The body reads the fourth argument as
 * the amount it formats through sprintf into D_80145AD4 with the `%7d` string
 * D_801D0D08 and never reads the third.
 * @source 0x801DA2F4 */
void drawShopMoneyPanel(u16 x, u16 y, s32 arg2, s32 amount);
/* Shop command row emitter of this EMI (src/bof3/ui/drawShopCommandRow.c),
 * reached from the panel state dispatcher dispatchCommandRowState with the panel task
 * root's x and field-6 halfwords, its bytes 0xA and 0xB and the constant 0:
 * it paints one 0x2D by 0x14 cell per command code of the five-byte record
 * D_801E59C0[group] and draws the label of each code. The two halfword
 * arguments are therefore the row origin, the first byte argument the command
 * group and the second the selected command; both are signed here because the
 * caller narrows the task root's x and field-6 halfwords with `lh` into them.
 * The fifth argument is never read by the body.
 * @source 0x801DA77C */
void drawShopCommandRow(s16 x, s16 y, u8 group, u8 selected, s32 arg4);
/* Shop row detail panel of this EMI (lifted in
 * src/bof3/ui/drawShopItemDetail.c); the shop forwarders call it with the
 * global panel task root, which carries the origin halfwords, the percent
 * byte, the selected row index, the multiplier byte and the row list pointer
 * at +0x20.
 * @source 0x801E3284 */
void drawShopItemDetail(PanelTask* task);

/* Shop command handler dispatcher of this EMI (src/bof3/ui/dispatchCommand.c);
 * it calls commandHandlerTable at 0x801E5D2C with the command id scaled by 4 as
 * the handler argument. The command-row sub-step handler
 * stepShopCommandSubstep calls it with its nonzero
 * three-value row index commandRowIndexState as the command id.
 * @source 0x801E1B80 */
void dispatchCommand(u8 arg0);

/* Shop ink panel drawer of this EMI (lifted in
 * src/bof3/ui/drawShopInkPanel.c); the sibling dispatcher dispatchInkPanelState draws
 * the panel through it with the panel task root's x and field-6 halfwords, which
 * reach it loaded with `lh` (the caller reads both fields as signed halfwords,
 * as against the `lhu` of the u16 prototype calls). Both parameters are
 * word-sized: the body narrows each one to the unsigned halfword its rectangle,
 * text and row arithmetic works with, so every use truncates the coordinate it
 * reads, with `andi 0xFFFF` for the unsigned pair of its rectangle call and a
 * sign-extending shift for each signed coordinate, and the definition is not
 * halfword-typed.
 * @source 0x801E1E80 */
void drawShopInkPanel(s32 x, s32 y);

/* Shop price list panel of this EMI (lifted:
 * src/bof3/ui/drawShopPriceListPanel.c); dispatchPriceListState calls it with the
 * global panel task root after the state dispatch. It reads the u16 x/field-6
 * halfwords at offsets 0x4/0x6, the bytes at 0xA/0xB/0xC and the count-prefixed
 * row list pointer at 0x20 of its first argument, so the argument is the panel
 * task root (same layout as drawShopItemDetail).
 * @source 0x801E2F04 */
void drawShopPriceListPanel(PanelTask* task);

/* Shop equipment category availability panel of this EMI (lifted in
 * src/bof3/ui/renderEquipCategoryAvailability2.c); the sibling dispatcher
 * dispatchPanelState1 forwards the global panel task root to it after the
 * state dispatch. Its body reads the u16 at offsets 0x4/0x6 and bytes at
 * 0x8/0x9/0xA/0xB/0xC/0xD plus the halfwords at 0x10/0x12 of its first
 * argument, so the argument is the panel task root (same layout as
 * drawShopItemDetail).
 * @source 0x801DC6FC */
void renderEquipCategoryAvailability(PanelTask* task);

/* Shop note-list panel of this EMI (lifted in
 * src/bof3/ui/renderNoteListPanel.c); the sibling dispatcher dispatchPanelState2
 * forwards the global panel task root to it after the state dispatch. Its body
 * reads the u16 x/field-6 halfwords at offsets 0x4/0x6 and the bytes at
 * 0x9/0xA/0xB/0xC/0xD of its first argument, so the argument is the panel task
 * root (same layout as drawShopItemDetail).
 * @source 0x801E112C */
void renderNoteListPanel(PanelTask* task);

/* Shop per-record skill list panel of this EMI (lifted in
 * src/bof3/ui/renderFieldSkillPanel.c); the sibling dispatcher
 * dispatchPanelState3 forwards the global panel task root to it after the
 * state dispatch. Its body reads the u16 x/field-6 halfwords at offsets 0x4/0x6
 * and the bytes at 0xA/0xB/0xC/0xD of its first argument and writes the 0xD
 * byte back, so the argument is the panel task root (same layout as
 * drawShopItemDetail).
 * @source 0x801E1710 */
void renderFieldSkillPanel(PanelTask* task);

/* Shop row value panel of this EMI (lifted in
 * src/bof3/ui/drawShopItemValue.c); forwardPanelTask2 forwards the global panel
 * task root to it. It reads the same task layout as drawShopItemDetail (u16 x/y
 * at 0x4/0x6 and bytes at 0xA/0xB/0xC/0xD of the argument).
 * @source 0x801E37F4 */
void drawShopItemValue(PanelTask* task);

/* Shop panel step in this EMI (unlifted); the sibling dispatcher dispatchListBuildState
 * forwards the global panel task root to it after the state dispatch. Its body
 * copies its first argument into a callee-saved register and reads the u16
 * x/field-6 halfwords at offsets 0x4/0x6 and the bytes at 0xB/0xC/0xD of that
 * argument (writing byte 0xD back), so the argument is the panel task root
 * (same layout as drawShopItemDetail).
 * @source 0x801E45C0 */
void func_801E45C0(PanelTask* task);

/* Shop panel emitter (this EMI); the dispatcher dispatchPanelFrameState forwards the
 * global panel task root to it. It reads the u16 x/y at 0x4/0x6 and the byte
 * at 0xA of the argument task (same layout as drawShopItemDetail and
 * func_801E45C0) and drives the primitive helpers drawFramedTexturedPanel,
 * renderPanelFrame, resolveTextHandle and drawEncodedTextAt with coordinates derived
 * from those fields.
 * @source 0x801E4DF4 */
void drawShopTexturePanel(PanelTask* task);

/* Shop panel emitter in this EMI (lifted: drawFieldGridPanel.c); the sibling
 * dispatcher dispatchFieldIconState forwards the global panel task root to it after the
 * state dispatch. Its body reads the u16 x/field-6 halfwords at offsets 0x4/0x6
 * of its first argument, so the argument is the panel task root (same layout as
 * drawShopItemDetail).
 * @source 0x801E4E9C */
void drawFieldGridPanel(PanelTask* task);

/* Shop field-record icon sprite emitter in this EMI (lifted:
 * src/bof3/ui/emitShopFieldIcon.c); called only by drawFieldGridPanel,
 * which passes the task's x/field-6 halfwords offset by its running icon
 * position, the record's byte at +0 as the icon kind and the mode byte 0. It
 * substitutes the kind 0xB when the kind byte is 4 and scenarioState is at least
 * 8, then emits one SPRT from the icon tile table D_801E600C. The first three
 * widths below are the widths observed at that call site (two `u16` truncated
 * coordinates and one `lbu`); the call site passes the literal 0 as the fourth
 * argument, and the lifted body masks that argument to a byte before its
 * 0/1/other colour choice, so it is declared `u8`.
 * @source 0x801E4FC8 */
void emitShopFieldIcon(u16 arg0, u16 arg1, u8 arg2, u8 arg3);

/* Shop panel frame drawer of this EMI (lifted in
 * src/bof3/ui/renderPanelFrame3.c), called by this EMI's panel emitters
 * renderRowSelectorPanel, renderShopPriceList, drawShopPriceListPanel,
 * drawShopTexturePanel and drawFieldGridPanel with two sign-extended task
 * halfwords (`lh`) and two small constants. It installs the texture page
 * GetTPage(0, 0, 0x380, 0x100) as a draw-mode packet and draws an 8-pixel cell
 * grid border with eight border-piece sprites; the two trailing counts are
 * bytes.
 * @source 0x801DD350 */
void renderPanelFrame(s16 x, s16 y, u8 w, u8 h);

/* Main-exe pair lookups the shop price list panel resolves once per row from
 * that row's (kind, index) bytes. getEquipRecordBase answers the record pointer the
 * body draws through drawEncodedTextAt and queries through func_801AF20C, and
 * func_80165E04's low byte selects the icon cell of D_801E5E0C. The widths
 * below are the widths observed at that call site (two `lbu` arguments), not a
 * recovered callee contract.
 * @source 0x80165D48 */
u8* getEquipRecordBase(s32 arg0, u8 arg1);
/* @source 0x80165E04 */
u32 func_80165E04(s32 arg0, u8 arg1);

/* Shop sort option panel (this EMI, lifted:
 * src/bof3/ui/renderShopSortOption.c); forwardSortOptionTask forwards the global
 * panel task root to it. It reads the u16 x/y at 0x4/0x6 of the argument task
 * (same layout as drawShopItemDetail) and emits the panel rectangle through
 * drawFramedTexturedPanel, the caption and the LOOK/High/Low option rows through
 * drawEncodedTextAt and the tile-record streams through drawSpriteRecordTable.
 * @source 0x801E3F5C */
void renderShopSortOption(PanelTask* task);

/* Shop party-member status box of this EMI (lifted in
 * src/bof3/ui/renderPartyMemberBox2.c); the sibling dispatcher
 * dispatchFieldListState calls it with the panel task root's x and field-6
 * halfwords, its byte 0xA and the constants 0 and 0. The byte argument indexes
 * the same 164-byte field records this target's isSkillRecorded scans
 * (0x80144968 + 0xA4 * index), and the fourth argument is the row flag byte;
 * the fifth argument is never read by the body.
 * @source 0x801D826C */
void renderPartyMemberBox(u16 x, u16 y, u8 index, u8 flag, u8 arg4);

/* Shop value-panel emitter in this EMI (lifted partial: drawShopValuePanel); the
 * phase step valuePanelPhaseStep draws the sliding shop value panel through it with
 * the panel x derived from the frame timer phaseTimer, the y constant 0x4C,
 * the overlay flag byte valuePanelVariantState, the main-RAM byte D_8018E260 and the
 * variant constant 1. The three trailing arguments are loaded with `lbu` at
 * that call site (flags word, row byte, stack byte); the widths below are the
 * widths observed at that call site, not a recovered callee contract.
 * @source 0x801DDFB0 */
void drawShopValuePanel(s16 arg0, s16 arg1, u32 arg2, u8 arg3, u8 arg4);

/* Shop panel strip emitter (this EMI); the phase step advancePanelSubstep calls it
 * with the fixed panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 * CLUT-bank byte clutBank as the fifth argument.
 * @source 0x801DAB90 */
void renderPanelStrip(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);

/* Shop panel prompt helper in this EMI (lifted:
 * src/bof3/ui/renderOptionPromptChoice.c); the sub-step handler
 * redrawStripConditionallySubstep calls it with no arguments
 * and the prompt consumers test the low byte of the result, so a nonzero value
 * reports that a choice was made. Its body submits the texture row 0x1C at row
 * 0x16 through drawEncodedTextAt with the value returned by resolveTextHandle(0xF),
 * masks a coordinate through drawCursorMarker, then tests the input halfwords
 * padCancelMaskState and confirmPadMaskState against GAME_FRONT_PAD_STATE, plays a cue through
 * queueFrontendCue on each accepted test and toggles the work-block byte
 * chargeArmedState. Every return path loads $v0 with the constant 1 or 0, so the
 * result is a whole word.
 * @source 0x801DA678 */
s32 renderOptionPromptChoice(void);

/* Shop panel row emitter in this EMI (unlifted); the phase step advancePanelRowStep
 * calls it with the phase-relative row coordinate (phaseTimer * 80 + 0x20),
 * the constant 0x30 and the constant 0. The first argument is sign-extended
 * from 16 bits at that call site, so the parameter is a signed halfword; the
 * second and third are plain word moves of small constants, so no width is
 * proven for them here, and the widths below are the widths observed at that
 * call site, not a recovered callee contract. Its body adds 0x10 to the first
 * argument through a 16-bit sign extension and strides the seven-entry table
 * at panelRecordSlotState by index * 0x38 while adding index * 0x38 + 6 to the second.
 * @source 0x801D67B0 */
void func_801D67B0(s16 arg0, s32 arg1, s32 arg2);

/* Shop three-row selector panel drawer (lifted:
 * src/bof3/ui/renderRowSelectorPanel.c); the phase steps
 * retreatShopUiSubstep,
 * stepChargePriceSubstep,
 * renderShopPanelsSubstep, selectorPanelPhaseStep and dispatchUiSubTable1 call
 * it with the panel row coordinate as the first argument (phaseTimer * 48 +
 * 0x6E for the count-up step, 0x6E - phaseTimer * 48 for its countdown mirror,
 * the fixed 0x6E for the others) and the y constant 0x4C. Both arguments are
 * plain word values at those call sites (the x coordinate is computed in a
 * word register and the y constant is materialized as an `li`), so no narrower
 * width is proven; the widths below are the widths observed at those call
 * sites, not a recovered callee contract. Its body emits the frame through
 * renderPanelFrame with 16-bit sign extensions (`sll`/`sra`), while
 * drawFramedTexturedPanel receives the same arguments truncated with `andi 0xFFFF`.
 * @source 0x801D6D6C */
void renderRowSelectorPanel(s32 arg0, s32 arg1);

/* @source 0x801E5D2C
 * @kind table — shop command handler pointers (this EMI, text blob
 * T_801E5144); dispatched by dispatchCommand with the command id
 * scaled by 4 as the handler argument. */
extern void (*commandHandlerTable[])(u32);

/* @source 0x801E5144
 * @kind table — shop UI state handler pointers (this EMI, the leading words of
 * the rodata tail); dispatched by dispatchShopUiState with the state byte
 * D_80148650 as index. */
extern void (*D_801E5144[])(void);

/* @source 0x801E52C4
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable with the phase byte D_80148651 as index. */
extern void (*shopPhaseFamilyTable[])(void);

/* @source 0x801E5360
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable2 with the phase byte D_80148651 as index. */
extern void (*flagRebuildPhaseTable[])(void);

/* @source 0x801E545C
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable3 with the phase byte D_80148651 as index. */
extern void (*slotPricePhaseTable[])(void);

/* Shop icon tiles: twelve 4-byte entries indexed by the icon kind byte of the
 * shop icon wrapper mapShopIconKind, which substitutes the highest kind 0xB when
 * its kind is 4 and the shared byte scenarioState is at least 8. Every clut column
 * is a multiple of 0x10, and the payload bytes after entry 0xB are string data
 * rather than further entries. Read-only payload data inside the rodata tail
 * (the extracted label T_801E5144 carries the segment), so no target-map row is
 * added.
 * @source 0x801E5850
 * @kind table */
extern ShopIconTile D_801E5850[];

/* Shop field-record icon tiles: twelve 4-byte entries indexed by the icon kind
 * byte of the shop field-record icon sprite emitter
 * emitShopFieldIcon, which substitutes the highest kind 0xB when its
 * kind is 4 and the shared byte scenarioState is at least 8. Same u/v/palette-byte
 * layout as D_801E5850, with the emitter drawing the smaller 0x24 by 0x28
 * sprite and adding 3 to the texture column and 5 to the texture row. Every
 * clut column is a multiple of 0x10, and the payload after entry 0xB is zero
 * fill followed by string data rather than further entries. Read-only payload
 * data inside the rodata tail (the extracted label T_801E5144 carries the
 * segment), so no target-map row is added.
 * @source 0x801E600C
 * @kind table */
extern ShopIconTile D_801E600C[];

/* Shop selection-cursor geometry: 36 bytes of six 6-byte cells addressed as
 * [slot][column] by renderShopListCursors, which multiplies the
 * saved/live slot cell by 12 and the kind cell by 6. The shipped payload holds
 * three rows of two entries: column 0 at x 0x11 with y 0x3E/0x74/0xAA and
 * column 1 at x 0x9D with y 0x41/0x75/0xA9, and the flag byte at +4 is 0 in
 * column 0 and 1 in column 1. Read-only payload data, so no target-map row is
 * added and the extracted rodata label carries the address.
 * @source 0x801E5BC8
 * @kind table */
extern ShopSelectionCell D_801E5BC8[3][2];

/* @source 0x801E5BEC
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable4 with the phase byte D_80148651 as index. */
extern void (*listSelectionPhaseTable[])(void);

/* @source 0x801E52D8
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * callUiSubTable with the phase byte D_80148652 as index. */
extern void (*panelStripPhaseTable[])(void);

/* @source 0x801E5D10
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable5 with the phase byte D_80148652 as index. */
extern void (*shopPhaseDispatchTable[])(void);

/* @source 0x801E52F0
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable1 with the phase byte D_80148652 as index. */
extern void (*submitEffectUnlessUnset[])(void);

/* @source 0x801E530C
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable1 with the phase byte D_80148652 as index. */
extern void (*valuePanelSubstepTable[])(void);

/* @source 0x801E5BFC
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable2 with the phase byte D_80148652 as index. */
extern void (*slotListSetupTable[])(void);

/* @source 0x801E5C08
 * @kind table */
extern void (*dimTileSubstepTable[])(void);

/* @source 0x801E5CFC
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable4 with the phase byte D_80148652 as index. */
extern void (*noteListSubstepTable[])(void);

/* @source 0x801E5CE8
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable5 with the phase byte D_80148651 as index. */
extern void (*phaseTimerHandlerTable[])(void);

/* @source 0x801E5D3C
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiPhaseTable6 with the phase byte D_80148651 as index. */
extern void (*shopPhaseStepTable[])(void);

/* @source 0x801E5D48
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable6 with the sub-step byte D_80148652 as index. */
extern void (*shopInitSubstepTable[])(void);

/* @source 0x801E5D50
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable7 with the sub-step byte D_80148652 as index. */
extern void (*listPanelSubstepTable[])(void);

/* @source 0x801E5D5C
 * @kind table — UI phase handler pointers (this EMI); dispatched by
 * dispatchUiSubTable8 with the sub-step byte D_80148652 as index. */
extern void (*shopSubstepDispatchTable[])(void);

/* @source 0x801E5D68
 * @kind table — handler pointers (this EMI); dispatched by dispatchPanelTaskHandler
 * with panel task byte 2 (panelTaskRoot->unk_00[2]) as index. */
extern void (*panelTaskStripTable[])(void);

/* Shop screen draw (lifted); called with no arguments by the phase step
 * finishListCursorsStep, the cursor/confirm handler
 * drawSwapSavedSelection and the
 * sub-step handler gateDimTileSubstep, all of which drop the result, so the call is
 * argument- and return-free at those sites.
 * @source 0x801DF6A8 */
void renderShopListCursors(void);

/* Shop selection swap (lifted: swapSelectionIds.c, 0x801DF478); called with no
 * arguments by the shop cursor/confirm handler
 * drawSwapSavedSelection when the saved
 * selection pair D_8014865A/selectionSlotIndexState already holds a real selection. It
 * returns the id to publish, or 0xFF when it published none.
 * @source 0x801DF478 */
u8 swapSelectionIds(void);

/* Shop header-row builder (lifted: func_801D7080_shop00.c); the save-data
 * prepare routine calls it with no arguments before drawing the row through
 * emitShopHeaderRow.
 * @source 0x801D7080 */
void formatShopHeaderRow(void);

/* Save-slot panel record copier (lifted: func_801D6CE4_shop00.c); the save-data
 * prepare routine hands it the selected save slot saveSlotCursorState and the save-data
 * block whose panel record at +0xCA0 is copied into that slot's record.
 * @source 0x801D6CE4 */
void copyPanelRecordState(u8 arg0, u8* arg1);
void appendFullscreenDimTile(void);
void appendFullscreenDimTileB(void);
void dimTileCountdownStep(void);

/* Shop UI state initializer in this EMI (lifted: initializeShopUiState,
 * 0x801E2650); called with no arguments by the sub-step handler
 * initShopUiSubstep.
 * @source 0x801E2650 */
void initializeShopUiState(void);

/* Shop background painter in this EMI (lifted:
 * renderBackgroundTilesKind, 0x801DBD24); called by the phase
 * step refreshListBackgroundStep and by renderShopListCursors with the
 * main-RAM index byte spriteGridIndexState. It masks the low byte of its argument and
 * uses it to index the D_801E5B1C table, which selects the index run of the
 * D_801E5AD0 tile blob and one of the four GetClut entries it collects, then
 * emits ten 0x20-wide semi-transparent sprite columns down the screen from the
 * D_801E5A24 atlas cells that run names.
 * @source 0x801DBD24 */
void renderBackgroundTilesKind(u32 kind);

/* Byte-swap helper in this EMI (already lifted); it exchanges two u8 values in
 * place and is called with two addresses inside the 128-slot main-RAM
 * skill-notes bank skillNotesBankTable by the scanner normalizeSkillBankPairs (adjacent
 * zero/non-zero byte pair) and by the cost sorters sortSkillNotesCost and
 * orderSkillNotesCost (the entry pair their swap decides on). Its body is
 * byte-identical to swapSelectionIdSlot and swapCellPair.
 * @source 0x801E1BB8 */
void swapSkillNoteEntries(u8* arg0, u8* arg1);

/* Skill-notes bank normalizer in this EMI (already lifted): it walks the
 * 128-slot main-RAM bank skillNotesBankTable and swaps adjacent byte pairs whose first
 * byte is zero and second byte is not. It runs first inside the command
 * handlers sortSkillNotesCost and orderSkillNotesCost.
 * @source 0x801E1BCC */
void normalizeSkillBankPairs(void);

/* Shop slot-list renderer in this EMI (lifted: renderNumberedShopStrip,
 * 0x801DEE64); called by the phase step refreshListBackgroundStep with no arguments. It
 * reads phaseTimer and the value tables through renderPartyMemberBox/sprintf/
 * drawGlyphString, then emits the slidable off-screen slot region through
 * func_801DF00C and the shop panel strip through renderPanelStrip.
 * @source 0x801DEE64 */
void renderNumberedShopStrip(void);

/* Slidable shop slot region in this EMI (unlifted) drawn by
 * renderNumberedShopStrip: it submits the shaded region through
 * func_801DC1F4 with the 0x12 by 0x15 size and then walks the off-screen count
 * byte D_801E6250, drawing one row per off-screen field record. The caller
 * passes the phase-derived x (0x96 + phaseTimer * 45 masked to 0xFFFF) and the
 * y constant 0x3B; both are re-sign-extended at the entry of the body, so the
 * widths below are the widths observed at that call site.
 * @source 0x801DF00C */
void func_801DF00C(u16 arg0, s32 arg1);

/* Main-exe front-end text emitter (unlifted, outside this EMI's payload) that
 * draws the shared text buffer D_80145AD4: renderNumberedShopStrip
 * passes the panel-relative signed x, the row y as a sign-extended halfword,
 * the alignment constant 0 and the buffer, so the widths below are the widths
 * observed at that call site, not a recovered callee contract. The address has
 * no prototype in this target before this lift; it is bound by the generated
 * undefined-symbol list, so no target-map row is added.
 * @source 0x80150098 */
void drawGlyphString(s32 arg0, s16 arg1, s32 arg2, u8* arg3);

/* Shop list/state rebuild in this EMI (resets fieldIndexCountState, refills the eight
 * shopFieldIndexTable entries, then rewrites uiWorkCursorState/0x32/0x33); called by the phase
 * advance handler rebuildListPhaseStep with no arguments.
 * @source 0x801E0F78 */
void rebuildShopListState(void);

/* Main-exe helper (unlifted, outside this EMI's payload) called once by
 * rebuildPanelRecordTable with the constant 1, the address of the
 * 0x18-byte-stride entry selected in the main-RAM table saveSlotEntryTable, the
 * constant 1, 0x1C and the constant 0xEA0 as the fifth (stack) argument. The
 * call site materializes every argument with a bare `addiu`/`addu` and drops
 * the result, so the widths below are the widths observed at that call site,
 * not a recovered callee contract. The address had no prototype in this target
 * before this lift; it is bound with a target-map row and WEAK_SYMBOL_AT.
 * The shop sub-step handler
 * drawShopSavePanel consumes the returned
 * value instead of dropping it: it sign-extends the low byte of the result and
 * plays the cue 0x107 when that byte reads -1, on both of its two calls, so the
 * return is declared as a word here and truncated at that call site.
 * @source 0x801EEC30 */
s32 runEachOccupiedStep(u32 arg0, void* arg1, u32 arg2, u32 arg3, u32 arg4);

/* Main-exe gate (unlifted, outside this EMI's payload) tested by the sub-step
 * handler renderValueActionId once the selected
 * panel action id D_8018E228 reads 0 or 2: a nonzero result makes that handler
 * play the cue 0x107 and re-arm the action id with 7, and a zero result re-arms
 * it with 9. The call site sets no argument registers and branches on the
 * returned word with a bare `beqz` (no low-byte mask), and only zero versus
 * nonzero is consumed, so the prototype is argument-free and the return width
 * below is the width observed at that call site, not a recovered callee
 * contract. Its behavior is not recovered. The address had no prototype in
 * this target before this lift; it is bound with a target-map row.
 * @source 0x801EF200 */
s32 testValueActionGate(void);

/* Shared flag-bank tester: the entry predicate checkShopEntryRequirement passes the
 * main-RAM bank base exeFlagBank and the flag index 0x6C and treats a nonzero
 * return as "flag set". The two-argument (base, flag) prototype is the one
 * carried by emi/etc/commu00/00, emi/etc/sisyou/00, emi/scenario/scena00/00,
 * emi/scenario/scena16/00 and emi/world00/area027/13. The shop phase step
 * publishShopFlagsUnless passes that same bank base
 * with the flag 0x77 and then the work-context word D_8014686C with the flag 5.
 * The address is bound with a target-map row and WEAK_SYMBOL_AT.
 * @source 0x8015B5D4 */
s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* Shared flag-bank setter of the same family as the tester above: the shop
 * phase step publishShopFlagsUnless clears the save
 * flag 0x77 by passing the main-RAM bank base exeFlagBank and the flag id, and
 * emi/etc/sisyou/00, emi/world00/area026/13 and emi/world00/area027/13 carry
 * the same (bank base, bit index) two-argument prototype. Every call site drops
 * the result, so the widths below are the widths observed at those call sites,
 * not a recovered callee contract.
 * @source 0x8015B580 */
void setSharedFlagBit(void* arg0, u8 bit_index);

/* Shared action starter called with a single bare action id by the shop phase
 * step publishShopFlagsUnless, which starts the
 * action 0xEF when the save flag 0x77 is set; ui lifts outside this target call
 * the same address with 0x5F and 0x63. Always a bare `addiu a0,zero,K` with the
 * result dropped, so the width below is the width observed at those call sites,
 * not a recovered callee contract.
 * @source 0x80150224 */
void startFrontendAction(s32 action_id);

/* Byte-list membership test lifted in src/bof3/ui/isSkillRecorded.c as a
 * 32-bit-returning function; the entry predicate checkShopEntryRequirement reads only its
 * low byte, which is why that call site truncates the result with (u8).
 * @source 0x801E4D4C */
s32 isSkillRecorded(u8 arg0);

typedef struct ShopValueRecord {
  u16 value;
  u8 unk_02[6];
} ShopValueRecord;

extern ShopValueRecord characterLevelGrowthTable[][99];

/* Main-RAM shop value tables: the u16 value at record offset 0 of the table
 * selected by lookupShopValueRecord's mode byte. Only the record stride is proven by
 * the original's index scaling (9/12/11/10 u16 = 18/24/22/20 bytes); the
 * record tails are not recovered (all four tables are zero-filled in the
 * shipped image, so no record content is observable).
 * @source 0x801C8974 @kind table */
extern u16 itemRecordValueTable[];
/* @source 0x801C90F2 @kind table */
extern u16 weaponRecordValueTable[];
/* @source 0x801C98B8 @kind table */
extern u16 armorRecordValueTable[];
/* @source 0x801C9E8E @kind table */
extern u16 accessoryRecordValueTable[];

/* Main-RAM CLUT-bank byte read as the fifth argument of the shop panel strip
 * emitter renderPanelStrip by the phase step advancePanelSubstep; the same address is
 * declared as clutBank by emi/etc/sisyou/00.
 * @source 0x80144952 @kind unknown */
extern u8 clutBank;

/* Main-RAM index byte read at the entry of the phase step refreshListBackgroundStep and
 * passed as the only argument of the shop background painter
 * renderBackgroundTilesKind, which
 * masks it to 0xFF and indexes the D_801E5B1C table with it. It is the byte
 * after the CLUT-bank byte clutBank; the two are separate target-map rows.
 * @source 0x80144953 @kind unknown */
extern u8 spriteGridIndexState;

/* Main-RAM amount drawn by the shop money panel drawer drawShopMoneyPanel,
 * which formats it through sprintf with the `%7d` string D_801D0D08; read as
 * the fourth argument of the panel dispatcher dispatchMoneyPanelState and of the shop
 * phase and sub-step handlers that draw the same panel.
 * @source 0x80144F50 @kind unknown */
extern s32 partyMoney;

/* Main-RAM byte table read by the shop panel dispatcher dispatchEquipPanelState with the
 * panel task byte 0xA as index; its byte result indexes fieldRecordIndexTable. The same
 * address is declared as D_80144F5A by emi/etc/game/00 (indexed there by the
 * mode byte) and it is owned by the shared map, so no target map row is added.
 * @source 0x80144F5A @kind unknown */
extern u8 D_80144F5A[];

/* Second main-RAM id byte list of the visible slots, walked by the selection
 * swap swapSelectionIds in step with D_80144F5A: every slot whose byte equals
 * the current selection id is overwritten with the saved one. Not owned by the
 * shared map; the generated undefined-symbol list carries the address, so no
 * target-map row is added.
 * @source 0x80144F5D @kind unknown */
extern u8 D_80144F5D[];

/* Main-RAM flag byte whose bits 3, 4 and 5 are the shop requirement ids 0xB,
 * 0xD and 0xE tested by the entry predicate checkShopEntryRequirement; the sisyou overlay
 * sets those same three bits in func_801D3A24_sisyou00. The address is owned by
 * the shared map, so no target map row is added.
 * @source 0x80144F59 @kind unknown */
extern u8 D_80144F59;

/* Main-RAM flag bank whose flag 0x6C is the shop requirement id 0xC read by
 * the entry predicate checkShopEntryRequirement through the shared flag tester
 * testSharedFlagBit, which takes this address as its base argument. The same bank
 * is declared by emi/etc/commu00/00, emi/etc/game/00, emi/world00/area027/13 and
 * emi/world03/area127/13; it is not owned by the shared map, so this target
 * declares it locally and adds a target-map row.
 * @source 0x80144F28 @kind unknown */
extern u8 exeFlagBank;

/* Main-RAM record index byte of the save flag bank area (exeFlagBank + 0x101):
 * the shop phase step
 * stateUpRowsTriples stores
 * 0xFF into it, the none-selected value the battle overlays store as 0x6A or
 * 0x18 at the same address and read as the selected-record index. Only those
 * stores are recovered here, so the byte stays at its original width. Not owned
 * by the shared map; declared locally with a target-map row.
 * @source 0x80145029 @kind unknown */
extern u8 frontSelection;

/* Shared pad-state halfword: the sub-step handler
 * renderShopPanelsSubstep only tests it for a nonzero value and
 * steps the UI sub-step byte D_80148652 back by one. Other overlays AND it with
 * the pressed-button masks confirmPadMaskState/padCancelMaskState (this target's
 * renderOptionPromptChoice
 * does the same) and test single bits such as 0x1000, so it carries the current
 * button state bits. It is not owned by the shared map, so this target declares
 * it locally and adds a target-map row.
 * @source 0x80145AA8 @kind unknown */
extern u16 GAME_FRONT_PAD_STATE;

/* Shared pressed-button mask tested against the same pad state GAME_FRONT_PAD_STATE: the
 * entry-0 sibling stepListItemOpen takes its
 * cue-0x106 cancel arm when this mask matches the pad state, and the pad helper
 * renderOptionPromptChoice
 * tests it next to
 * confirmPadMaskState against that state. emi/etc/sisyou/00 and emi/world00/area030/04
 * declare the same address. The shared map does not own it; the
 * D_<address> name binds to its own address, so no target-map row is added.
 * @source 0x80145AC4 @kind unknown */
extern u16 padCancelMaskState;

/* Main-RAM halfword cells cleared together (`sh $zero`) by the sub-step handler
 * confirmPanelExitStep on its cue 0xD0 path, immediately before it arms sub-step
 * 0x14. The two stores are adjacent and hand-written to $at in the original;
 * the addresses have no other reference in this target and are not owned by
 * the shared map, so each keeps its own scalar declaration and target-map row.
 * panelExitHighState is declared volatile u16 by emi/battle/battle/15.
 * @source 0x80145AC6 @kind unknown */
extern u16 panelExitLowState;
/* @source 0x80145AC8 @kind unknown */
extern u16 panelExitHighState;

/* Main-RAM leading byte of the 0x140-byte-stride record table walked as the
 * D_80146254 records at characterIndexTable by emi/etc/game/00, emi/etc/sisyou/00 and
 * emi/battle/battle/03. Read by this target's drawEquipPanelTask to select the
 * record named by its task byte 0xC and passed as the third argument of the
 * equipment-slot block renderEquipSlotRows and the shop row
 * emitter func_801D9254. The address is not owned
 * by the shared map, so this target declares it locally and adds a target-map
 * row.
 * @source 0x80145FCC
 * @kind table */
extern u8 characterIndexTable[];

/* Main-RAM byte read as the row argument of the value-panel emitter
 * drawShopValuePanel by the phase step valuePanelPhaseStep, which loads it with `lbu` and
 * passes it as the emitter's fourth argument. Zero-filled in the shipped
 * payload, so its role is not observable there; kept raw at the access width.
 * @source 0x8018E260
 * @kind unknown */
extern u8 D_8018E260;

/* Word-typed view of the same main-RAM shop value cell, the second name that
 * address carries: the sub-step handler
 * armShopValueSubstep arms that cell through this view at
 * every selection store it makes and the original rematerialises the symbol at
 * each of them (lui %hi / sw %lo) instead of keeping the address in a register,
 * which a byte declaration reached through a pointer cast does not reproduce.
 * Zero-filled in the shipped payload, so its role is not observable there; the
 * stored values below are the handler's own arming constants. The cell is not
 * owned by the shared map, so this target's map names the word view in the single
 * row it holds for the address and the byte name above keeps binding its own
 * address from its `D_<address>` spelling.
 * @source 0x8018E260 @kind unknown */
extern u32 shopValueSelectionState;

/* Main-RAM action id of the shop save/load panel: it is read and written as a
 * whole word (`lw`/`sw`), so it is declared at word width. The sub-step handler
 * renderShopValueSave arms it with 5 while the
 * remaining-capacity byte saveListCapacityState leaves room for another entry and with 4
 * when that byte is zero, and the sibling handlers
 * armShopValueSubstep, func_801D4E74,
 * drawShopSavePanel,
 * renderIdSubstepTimer and
 * drawSlotMemoryCard read
 * or rewrite it as the selected panel action, which takes
 * the values 0..3, 6, 8 and 0xA there. The
 * lifted handler renderValueActionId gates on it
 * while it reads 0 or 2 and re-arms it with 7 or 9.
 * Its role beyond that selection is not recovered. It lies in main RAM outside
 * this EMI's payload and is not owned by the shared map; the D_<address> name
 * binds its own address, so no target-map row is added.
 * @source 0x8018E228 @kind unknown */
extern u32 D_8018E228;

/* Main-RAM table of 0x18-byte entries scanned by rebuildPanelRecordTable:
 * for each of the three panel records it walks the entries in order, forms the
 * entry address 0x8018E990 + 0x18 * j and passes it to runEachOccupiedStep together
 * with the constants 1, 1, 0x1C and 0xEA0, and compares the entry's byte at
 * +0x11 minus 0x30 against the panel record index 0..2 to select that record's
 * entry. The table lies in main RAM outside this EMI's payload, is not owned by
 * the shared map and had no reference in this target before this lift, so it is
 * declared locally with a target-map row. Only the 0x18 stride and the +0x11
 * byte position are proven by the original's index scaling and by that byte's
 * separate `lbu`; the entry's other bytes are not recovered, so the leading and
 * trailing runs stay unnamed padding and the scanned byte keeps the raw
 * `unk_11` spelling. The named struct-array field is required: it is what makes
 * the compiler emit the original's symbol-relative
 * `lui $at, %hi(entry); addu $at, $at, scaled_index; lbu %lo(...)($at)` form
 * instead of materialising the table address into a callee-saved register.
 * The +0x14 word is read whole (`lw`) by the save-slot collector
 * collectSaveSlotsBlocks, which splits it into a 13-bit low half
 * and the bits above 13; that word is the only typed member of the entry.
 * @source 0x8018E990 @kind table */
typedef struct ShopSlotEntry {
  u8 unk_00[0x11];
  u8 unk_11;
  u8 unk_12[2];
  u32 unk_14;
} ShopSlotEntry;
extern ShopSlotEntry saveSlotEntryTable[];

/* Main-RAM state-byte table read by the shop panel dispatcher dispatchEquipPanelState as
 * the third argument of drawShopEquipPanel, indexed by D_80144F5A[task byte
 * 0xA].
 * The same address is declared as fieldRecordIndexTable by emi/battle/battle/03, which
 * indexes it with a battle state byte; kept raw because the byte meanings are
 * not recovered.
 * @source 0x80181B10 @kind unknown */
extern u8 fieldRecordIndexTable[];

/* Main-RAM field-record table: eight 164-byte (0xA4) records starting at
 * 0x80144968. The phase step commitSlotRowFlag rebuilds the record selected by
 * characterIndexTable through rebuildFieldRecord, this target's rebuildFieldRecordSlots walks
 * the same eight records, and emi/etc/game/00 (status bytes +0x0E..+0x13) and
 * emi/battle/battle/03 (41-word records) declare the same table. The address is
 * not owned by the shared map, so this target declares it locally and adds a
 * target-map row.
 *
 * The record's +5 byte is its id: the sub-step handler rebuildShopSlotLists
 * reads it as its own byte list indexed by the record offset, and the id lists
 * it fills (D_80144F5A, D_801E6244) are the values fieldRecordIndexTable maps back to a
 * record index in the panel dispatchers. It is reached through this owning
 * table with the +5 offset rather than a second symbol at 0x8014496D, because
 * the original folds the offset into the same `%lo` immediate.
 * @source 0x80144968 @kind table */
extern u8 characterRecordTable[];

/* Six-slot id byte table of this EMI payload, read by drawShopEquipPanel as the
 * third argument of func_801AEA80 once per equipped-item slot: the six bytes are
 * 8, 0x0A, 9, 0x0B, 0x0C and 0x0C, the two bytes after them are never read, and
 * the meaning of the ids is not recovered, so the table stays address-anchored
 * at the original byte width and keeps the generated name it had as an asm
 * reference.
 * @source 0x801E5834 @kind table */
extern u8 D_801E5834[];

/* "EQUIP" caption of the shop equipment panel, handed to drawEncodedTextAt by
 * drawShopEquipPanel as its fifth argument. It sits in the same payload rodata
 * run as the row captions D_801E5828 ("Def"), D_801E582C ("Int"),
 * D_801E5830 ("Agl") and D_801E5844 ("EXP"); the name stays the generated one
 * because only the text, not its owner, is recovered.
 * @source 0x801E583C @kind data */
extern const char D_801E583C[];

/* Main-RAM byte inside each 164-byte field record, at offset +0x19: the phase
 * step commitSlotRowFlag writes 1 << (s8)selectionSlotIndexState into it for the record selected
 * by characterIndexTable, so the field is a bit mask byte whose contents are not
 * recovered. Declared as its own byte list at the original access width (the
 * sibling fieldRecordSkillTable is the same record's +0x7A list); no target-map row
 * existed for it before this lift.
 * @source 0x80144981 @kind unknown */
extern u8 fieldSlotMaskTable[];

/* Main-RAM bit-flag byte at offset +0x07 of each 164-byte field record of the
 * table characterRecordTable: the shop list/state rebuild rebuildShopListState scans the eight
 * records and keeps the index of every one whose low bit is set. Declared as
 * its own byte list at the original access width (the sibling fieldSlotMaskTable is
 * the same record's +0x19 list); no target-map row existed for it before this
 * lift.
 * @source 0x8014496F @kind unknown */
extern u8 fieldRecordFlagTable[];

/* Main-RAM skill lists scanned by isSkillRecorded. fieldRecordSkillTable is the ten-slot
 * list at offset +0x7A of the field records (record base 0x80144968, stride
 * 164); skillNotesBankTable is the 128-slot global skill-notes bank.
 * @source 0x801449E2 @kind table */
extern u8 fieldRecordSkillTable[];
/* @source 0x8014546C @kind table */
extern u8 skillNotesBankTable[];

/* Front-end play-time clock bytes formatted as the two h/m digit fields of the
 * shop header row by formatShopHeaderRow: the byte at 0x80144FC0 is the hour cell and
 * the byte at 0x80144FC1 the minute cell, each read with `lbu` and split into
 * its tens and units halves through the unsigned divide-by-ten sequence. Both
 * addresses are owned by the shared map, so no target-map row is added. They are
 * plain `u8` here: the original folds one byte access per source expression with
 * no volatile reload side effects (emi/etc/game/00 reads the same cells as the
 * front-end clock and declares its own reviewed widths, including a volatile
 * view).
 * @source 0x80144FC0 @kind unknown */
extern u8 D_80144FC0;
/* @source 0x80144FC1 @kind unknown */
extern u8 D_80144FC1;

/* Second cell of the same play-time clock, below the minute cell D_80144FC1 and
 * above the sub-second byte D_80144FC3: the save handler
 * drawSlotMemoryCard formats the hour, minute and
 * this byte as the three `%02d` fields of its game-time stamp string, so the
 * stamp records the elapsed play time of the save it is about to write.
 * Owned by the shared map, so no target-map row is added.
 * @source 0x80144FC2 @kind unknown */
extern u8 D_80144FC2;

/* Sub-second byte below the minute cell D_80144FC1 in the same play-time clock:
 * it wraps to zero when it reaches 30, then the second cell D_80144FC2 wraps at
 * 60, then the minute cell D_80144FC1 wraps at 60. The shop clock panel
 * drawer drawShopClockPanel compares it against 0xF with `lbu` and `sltiu`, so
 * the separator between the hour and minute fields is drawn for the first half
 * of every sub-second period. Owned by the shared map, so no target-map row is
 * added.
 * @source 0x80144FC3 @kind unknown */
extern u8 D_80144FC3;

/* Main-RAM level byte formatted as the two digits of the `Lv.` field of the
 * same header row by formatShopHeaderRow, which loads it once per digit with `lbu` and
 * splits each load into tens and units. It is the +6 byte of the first 164-byte
 * field record of characterRecordTable; the phase step
 * drawListChargeConfirm charges 10 per level of a record and
 * reaches that byte through the owning table (characterRecordTable[record_offset + 6]),
 * because the original folds the offset into the same `%lo` immediate. Not
 * owned by the shared map, so this target declares it locally and adds a
 * target-map row.
 * @source 0x8014496E @kind unknown */
extern u8 partyLevelTable;

/* Shared sprintf work buffer of the front-end row formatters: the row builder
 * formatShopHeaderRow clears its 0x40 bytes through `sb` and hands it to sprintf as
 * the destination. The address is owned by the shared map, so no target-map row
 * is added.
 * @source 0x80145AD4 @kind unknown */
extern u8 D_80145AD4[];

/* Byte at +0x11 of the same shared text buffer: the save-name prefix
 * saveNameFormatStrings carries no terminator, so the name sprintf writes there continues
 * into the payload's "%02d" and its 18 characters end with the two digits of
 * the selected slot, which leaves this byte holding the units digit. The
 * save-write handler
 * drawShopSavePanel reads it with one
 * `lbu` right after that format, adds 0xD1 to it and publishes the result into
 * the bracket-entry byte headerSlotIndexState, so a units digit of 0..9 becomes the
 * 1-based index 1..10. Only that digit is recovered from the buffer, so the
 * cell is declared on its own and stays address-anchored at the original byte
 * width.
 * Not owned by the shared map, and the D_<address> name binds its own address,
 * so no target-map row is added.
 * @source 0x80145AE5 @kind unknown */
extern u8 D_80145AE5;

/* EMI-local decimal format string "%d" passed to sprintf by
 * renderNumberedShopStrip: it formats the one-based ordinal of
 * the visible slot whose row is being drawn into the shared text buffer. The
 * payload holds it unmodified. Not owned by the shared map; declared locally
 * with a target-map row.
 * @source 0x801D0E60 @kind rodata */
extern const char slotOrdinalFormatStrings[];

/* EMI-local decimal format string "%d" (the payload holds the two bytes `%d`
 * and a terminator here) passed to sprintf by the sub-step handler
 * emitStripAmountSubstep: it formats ten times
 * the main-RAM byte chargeAmountState into the shared text buffer D_80145AD4, which
 * the same handler then submits through func_8016620C. Not owned by the shared
 * map; declared locally with a target-map row.
 * @source 0x801D0C1C @kind rodata */
extern const char chargeAmountFormatStrings[];

/* EMI-local format string of the shop slot price list: it formats the row
 * amount into the shared text buffer D_80145AD4, and the payload holds the
 * three size characters, the literal "Z" and a terminator at 0x801D0CDC, so the
 * amount is drawn as a zenny price. The slot price list sets the buffer's
 * fourth byte to 0x60 after that sprintf. Not owned by the shared map;
 * declared locally with a target-map row.
 * @source 0x801D0CDC @kind rodata */
extern const char slotPriceFormatStrings[];

/* EMI-local table of the ten full-width digit strings: the ten 4-byte char
 * pointers at 0x801E5434 point at the Shift-JIS "0".."9" strings of
 * 0x801E540C..0x801E5430 (one 2-byte glyph plus a terminator each), and
 * formatShopHeaderRow passes two of them per formatted number as the `%s` arguments
 * of the header row (tens then units). Not owned by the shared map; declared
 * locally with a target-map row.
 * @source 0x801E5434 @kind table */
extern const char* digitGlyphStringTable[];

/* EMI-local table of requirement lists for the shop entry predicate
 * checkShopEntryRequirement, which indexes it with the entry id byte and walks the
 * 0xFF-terminated byte list it selects: the 17 live entries 0..0x10 point into
 * the list block at 0x801E5F6C..0x801E5FBD (entry 0 -> {0xAA, 0x27, 0x03,
 * 0x14}, entry 0x10 -> {0x9E, 0xAB, 0x26}); entries 0xB..0xE (11..14) are empty
 * lists, which is why those four ids are answered by the flag tests in
 * checkShopEntryRequirement instead. Not owned by the shared map; declared locally with a
 * target-map row.
 * @source 0x801E5FC0 @kind table */
extern u8* shopRequirementTable[];

/* EMI-local byte selecting the table entry formatted into the bracketed slot
 * of the header row built by formatShopHeaderRow. Zero-filled in the shipped payload,
 * so its role is not observable there; kept raw at the access width. Not owned
 * by the shared map; declared locally with a target-map row.
 * @source 0x801E6108 @kind unknown */
extern u8 headerSlotIndexState;

/* EMI-local Shift-JIS format string of the shop header row (the
 * "(%s) %s%s h %s%s m Lv.%s%s" row) passed to sprintf by formatShopHeaderRow. Not
 * owned by the shared map; declared locally with a target-map row.
 * @source 0x801D0C98 @kind rodata */
extern const char modeEventIdsTable[];

/* EMI-local 16-character save-name prefix of this game ("BASLUS-00422BOF3", the
 * PSX save-file name prefix, stored without a terminator inside those 16 bytes)
 * that the save-slot collector collectSaveSlotsBlocks compares
 * against the first 0x10 bytes of every directory entry through strncmp. The
 * payload holds it unmodified, so the contents above are original data. Not
 * owned by the shared map, so this target declares it locally and adds a
 * target-map row.
 * @source 0x801D0C20 @kind rodata */
extern const char saveNameFormatStrings[];

/* EMI-local game-time stamp format string of the save handler
 * drawSlotMemoryCard: the payload holds
 * "BOF3-%02d/%02d/%02d" here, and that handler formats it into the shared text
 * buffer D_80145AD4 with the play-time clock bytes D_80144FC0, D_80144FC1 and
 * D_80144FC2 before copying the result into the record it submits to the
 * memory-card routine runEachOccupiedStep. Not owned by the shared map; declared
 * locally with a target-map row.
 * @source 0x801D0C68 @kind rodata */
extern const char saveTimestampFormatStrings[];

/* EMI-local save-name pattern handed to the main-exe directory reader
 * readSaveDirectoryEntries by the save-slot collector collectSaveSlotsBlocks:
 * the payload holds the two bytes "*" and a terminator here, and the reader is
 * called with the 0x10 entry limit that the collected list never exceeds. Not
 * owned by the shared map, so this target declares it locally and adds a
 * target-map row.
 * @source 0x801D0C94 @kind rodata */
extern char saveDirectoryPatternStrings[];

/* Main-RAM ability record table: 0x14-byte records at 0x801CA70C whose cost
 * byte at +0x0E is the sort key of the skill-notes ordering command handler
 * sortSkillNotesCost, which reads the byte at 0x801CA71A as
 * abilityObjects[kind].cost. The record layout is owned by
 * include/battle/ability.h; the same address is declared as abilityObjects by
 * emi/etc/game/00 and as ABILITY_OBJECTS by emi/battle/battle/03.
 * @source 0x801CA70C @kind table */
extern AbilityObject abilityObjects[];

/* Original SHOP dispatcher, the overlay entry lifted at 0x801D0EA0. Game00's
 * call at 0x801993D8 supplies no arguments and ignores the result, and the
 * dispatch forwards nothing to the selected handler, so the entry takes and
 * returns nothing.
 * @source 0x801D0EA0 */
void dispatchShopUiState(void);

void prepareSaveDataImage(void);

#endif
