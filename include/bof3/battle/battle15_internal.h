#ifndef EMI_BATTLE_15_INTERNAL_H
#define EMI_BATTLE_15_INTERNAL_H

#include "bof3/bof3.h"
#include "panel/task.h"
#include "gpu/prim.h"
#include "battle/ram.h"

/* Active work and selection-record pointers, reconstructed at 0x8014639C. */
typedef struct BattleSelectionPointers {
  u8 *work;
  s16 *record;
} BattleSelectionPointers;

typedef void (*BattleSelectionHandler)(void);
typedef struct BattleSelectionDispatchTable {
  BattleSelectionHandler handlers[3];
} BattleSelectionDispatchTable;

typedef struct BattleSelectionAction {
  BattleSelectionHandler handler;
  u32 unk_04;
} BattleSelectionAction;

typedef struct BattlePanelTaskDispatchTable {
  BattleSelectionHandler handlers[5];
} BattlePanelTaskDispatchTable;

/* The four battle work-state handlers at 0x800969C4, dispatched by work byte
 * 0x01 in callBattleWorkState. */
typedef struct BattleWorkStateDispatchTable {
  BattleSelectionHandler handlers[4];
} BattleWorkStateDispatchTable;

typedef struct BattleLocalPanelEntry {
  u8  owner_index;
  u8  unk_01;
  u16 panel_id;
} BattleLocalPanelEntry;

/* 0x118-byte local panel record: the kind byte read by compactPanelEntryList (and by
 * the BATTLE_LOCAL_PANEL_OWNER_KIND view) comes first; the rest is unnamed. */
typedef struct BattleLocalPanelRecord {
  u8 kind;
  u8 unk_01[0x117];
} BattleLocalPanelRecord;

typedef struct BattlePanelTask {
  u8  unk_00[3];
  u8  state;
  u16 x;
  s16 field_06;
} BattlePanelTask;

/* Panel box record as drawBattleLocalPanel reads it: the box origin at +0x04/+0x06 is
 * read as unsigned halfwords here (the same halfwords other panel passes read
 * through the signed BattlePanelTask view) and the box size bytes at
 * +0x08/+0x09 lie past the end of BattlePanelTask. */
typedef struct BattlePanelBoxTask {
  u8  unk_00[3];
  u8  state;
  u16 x;
  u16 y;
  u8  width;
  u8  height;
} BattlePanelBoxTask;

typedef struct BattleSelectionKind {
  u16 mask;
  u8  unk_02[0x12];
} BattleSelectionKind;

typedef struct BattleSelectionFlags {
  u8 flags;
  u8 unk_01[0x13];
} BattleSelectionFlags;

typedef struct BattleWork {
  u8  unk_00[0x08];
  u8  unk_08;
  u8  unk_09[0x03];
  s32 unk_0C;
  s32 unk_10;
  u8  unk_14[0x1C];
  u16 unk_30;
  u16 unk_32;
  u32 range_axis_34;
  u32 range_axis_38;
  u8  unk_3C[0x02];
  u16 unk_3E;
} BattleWork;

typedef struct BattleRange {
  u8  unk_00[0x34];
  u32 range_axis_34;
  u32 range_axis_38;
  u8  unk_3C[0x02];
  u16 unk_3E;
} BattleRange;

typedef struct BattleLocalWork {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  u8 unk_04;
  u8 unk_05[0x81];
  u8 unk_86;
  u8 unk_87;
  u8 unk_88[0x9C];
  /* Flag word read by queryParticipantArmedStatus at 0x80145FB4 (record + 0x124). */
  u32 unk_124;
  u8 unk_128[0x18];
} BattleLocalWork;

typedef struct BattleStatusSlots {
  u8 slots[10];
  u8 unk_0A[0x136];
} BattleStatusSlots;

typedef struct BattleLocalOffsetPair {
  s16 values[4][2];
} BattleLocalOffsetPair;

typedef struct Unk801EBF08 {
  u8  unk_00;
  u8  unk_01;
  u8  unk_02[0x126];
  volatile u32 unk_128;
} Unk801EBF08;

typedef struct BattleRecord {
  u8 unk_00;
  u8 unk_01;
  u8 unk_02;
  u8 unk_03;
  u8 unk_04;
  u8 unk_05[0xFB];
  /* Flag word read by queryParticipantArmedStatus at 0x801EB730 (record + 0x100). */
  u32 unk_100;
  u8 unk_104[0x14];
} BattleRecord;


extern PanelTask* battlePanelRoot; /* @source 0x80148648 @kind unknown */

/* Scratchpad work-area pointer (volatile cell at 0x1F800044).
 * Reloaded per access to match original codegen. */
extern u8* volatile g_battle_work; /* @source 0x1F800044 @kind data */
extern BattleSelectionDispatchTable battleWorkDispatchTable; /* @source 0x80096994 @kind unknown */
extern BattleSelectionDispatchTable battleWorkStepTable; /* @source 0x800969A0 @kind unknown */
extern BattleSelectionDispatchTable battleWorkStateTable; /* @source 0x800969AC @kind unknown */
extern BattleSelectionDispatchTable gridSlotCursorTable; /* @source 0x800969B8 @kind unknown */
extern volatile u32 dispatchContextState; /* @source 0x801459F0 @kind unknown */
extern s8 clampedS8Table[]; /* @source 0x800B4E8C @kind unknown */
extern u8 classSlotLowTable[]; /* @source 0x800B4E94 @kind table */
extern u8 classSlotHighTable[]; /* @source 0x800B4E99 @kind table */
extern u8 classSlotMidTable[]; /* @source 0x800B4E9E @kind table */
extern u8 entryCostTable[]; /* @source 0x800B4C7C @kind table */
extern u8 listedEntryTable[][3]; /* @source 0x800B4D58 @kind table */
extern BattleSelectionHandler workFlagStepHandlers[]; /* @source 0x800B6BF4 @kind unknown */
extern BattleRecord enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind unknown */
extern u8 entryCostAccumulator; /* @source 0x801463B8 @kind unknown */
extern u8 activeEntryListState[]; /* @source 0x801463C4 @kind unknown */
extern u8 activeListMatchCount; /* @source 0x801463C7 @kind unknown */
typedef struct BattleIdentityRecord {
  u8 id;
  u8 unk_01[0x87];
} BattleIdentityRecord;

extern BattleIdentityRecord battlerIdentityTable[]; /* @source 0x800E4050 @kind unknown */

u32 checkWorkRangeAgainst(BattleRange *range, u32 value);
u32 queryParticipantArmedStatus(void);
u8 *findOwnerRecord(u8 id);
void func_800AE9C4(u8 selector);

/* Absolute-address globals. Bound via WEAK_SYMBOL_AT in symbols.c; values
 * equal the symbol-name addresses. */
extern BattlePanelTaskDispatchTable panelDispatchHandlers; /* @source 0x800969E4 @kind table */
extern BattlePanelTaskDispatchTable panelMotionTaskTable; /* @source 0x80096A14 @kind unknown */
extern BattleSelectionDispatchTable panelHorizontalStepTable; /* @source 0x800969F8 @kind unknown */
extern BattleSelectionDispatchTable panelStepStateHandlers; /* @source 0x80096A08 @kind table */
extern BattleSelectionDispatchTable panelMotionStateTable; /* @source 0x80096A34 @kind unknown */
extern BattleSelectionDispatchTable panelTaskStateHandlers; /* @source 0x80096A40 @kind table */
/* Mode values 1..4 select battle work adjustments. Value 2 also reduces
 * positive damage for a local selection. Gameplay mode labels are unresolved. */
extern u8 battleAdjustmentModeState; /* @source 0x80144F58 @kind unknown */
extern s32 battleFlagMaskTable[]; /* @source 0x80144F60 @kind unknown */
extern volatile u32  kindFlagMaskTable[]; /* @source 0x80144F80 @kind unknown */
extern u16 battlerSetupStateTable[]; /* @source 0x80145FAA @kind unknown */
/* Shared runtime flag byte raised by enterSelectionWhenReady once the EXE-side EMI
 * loader reports ready; its consumer is outside this target. */
extern u8 paletteStageSerial; /* @source 0x80145988 @kind unknown */
extern volatile u32  publishedWorkRecordPointer; /* @source 0x80146250 @kind unknown */
extern volatile u8   D_801462E0; /* @source 0x801462E0 @kind unknown */
extern volatile u8   D_801462E1; /* @source 0x801462E1 @kind unknown */
extern volatile u8   battleDispatchStep; /* @source 0x801462E2 @kind unknown */
extern volatile u8   D_801462E3; /* @source 0x801462E3 @kind unknown */
extern BattleSelectionHandler slotSubstateTable[]; /* @source 0x800B43C0 @kind unknown */
extern BattleSelectionHandler secondarySubstateTable[]; /* @source 0x800B4450 @kind unknown */
extern BattleSelectionHandler battleModeHandlerTable[]; /* @source 0x800B5108 @kind unknown */
extern BattleSelectionHandler listCursorHandlerTable[]; /* @source 0x800B43D4 @kind unknown */
extern BattleSelectionHandler battleSelectionHandlerTable4[]; /* @source 0x800B4CAC @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable42[]; /* @source 0x800B4CC8 @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable43[]; /* @source 0x800B4CD0 @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable45[]; /* @source 0x800B4CE4 @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable46[]; /* @source 0x800B4D00 @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable47[]; /* @source 0x800B4D14 @kind table */
extern BattleSelectionHandler battleSelectionHandlerTable48[]; /* @source 0x800B4D30 @kind table */
extern BattleSelectionHandler confirmSubstateTable[]; /* @source 0x800B43EC @kind unknown */
extern BattleSelectionHandler resultSubstateTable[]; /* @source 0x800B43F4 @kind unknown */
extern BattleSelectionHandler finalizeSubstateTable[]; /* @source 0x800B4408 @kind unknown */
extern BattleSelectionHandler scriptQueueSubstateTable[]; /* @source 0x800B4418 @kind unknown */
extern BattleSelectionHandler slotInitHandlerTable[]; /* @source 0x800B44A0 @kind unknown */
extern BattleSelectionHandler delegatingSubstateTable[]; /* @source 0x800B4428 @kind unknown */
extern BattleSelectionHandler eventDispatchSubstateTable[]; /* @source 0x800B4458 @kind unknown */
extern BattleSelectionHandler queueEventSubstateTable[]; /* @source 0x800B446C @kind unknown */
extern BattleSelectionHandler selectionStepSubstateTable[]; /* @source 0x800B447C @kind unknown */
extern BattleSelectionHandler selectionInitSubstateTable[]; /* @source 0x800B448C @kind unknown */
extern BattleSelectionHandler battleSelectionHandlerTable44[]; /* @source 0x800B44C8 @kind table */
extern BattleSelectionHandler offsetStepHandlerTable[]; /* @source 0x800B44D4 @kind unknown */
extern BattleSelectionHandler battleSelectionHandlerTable442[]; /* @source 0x800B44E4 @kind table */
extern BattleSelectionHandler battlePanelOuterState[]; /* @source 0x800B6E08 @kind table */
extern BattleSelectionHandler battlePanelStateHandler[]; /* @source 0x800B6E20 @kind table */
extern BattleSelectionHandler battlePanelStateHandler2[]; /* @source 0x800B6E34 @kind table */
extern BattleSelectionHandler battlePanelStateHandler3[]; /* @source 0x800B6E50 @kind table */
extern BattleLocalOffsetPair localOffsetPairTable[]; /* @source 0x800B6C90 @kind unknown */
extern u8 offsetPairModeTable[]; /* @source 0x800B6D00 @kind unknown */
/* Eight-byte rodata blocks holding the "1" and "0" cursor-label strings at
 * +0x02; drawBattlePanelSlots passes their base addresses to drawSpriteRecordTable. */
extern u8 cursorLabelString1[]; /* @source 0x800B6D20 @kind string */
extern u8 cursorLabelString0[]; /* @source 0x800B6D28 @kind string */
/* "Data"/"Pick"/"Best" string run; drawBattlePanelSlots passes &panelSlotLabels[slot*3]
 * (three u16 rows, six bytes per panel slot) as the label record of each slot. */
extern u16 panelSlotLabels[]; /* @source 0x800B6D30 @kind string */
extern u8 D_801462E4; /* @source 0x801462E4 @kind unknown */
extern u8 battleModeIndex; /* @source 0x801462EA @kind unknown */
extern volatile u8   battleSelectionGate; /* @source 0x801462EF @kind unknown */
/* Shared active-record count (config/targets/shared/symbols.txt); adjustBattleWorkValues
 * re-reads it in both loop conditions. */
extern volatile u8   localBattlerCount; /* @source 0x801462F0 @kind unknown */
extern u8            partyCounter; /* @source 0x801462F1 @kind unknown */
extern volatile u8   selectionStepCounter; /* @source 0x80146303 @kind unknown */
extern volatile u16  panelExitHighState; /* @source 0x80145AC8 @kind unknown */
/* sprintf work buffer of the panel label row: drawBattleLocalPanel formats the
 * battler index into it and prints it through drawTextBufferAt. Declared as a
 * named symbol so both uses materialize the buffer address through %hi/%lo. */
extern u8            D_80145AD4[]; /* @source 0x80145AD4 @kind unknown */
extern u8*           activeSelectionSlotState; /* @source 0x801EB4D8 @kind unknown */
/* Pointer cell holding the current local battle-work record; its byte 0x01 is
 * the byte compared with 5 by pollReadyInvokeHelper. */
extern BattleLocalWork* battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern u8            classSlotValuesTable[]; /* @source 0x801EBEFA @kind unknown */
extern u8*           battleMessageSlotState; /* @source 0x801EBF08 @kind unknown */
/* Sixteen-entry UI ring shared with the battle UI overlay: entries stride eight
 * bytes from 0x801EB5B0 and uiRingTail is the producer index. initSelectionStateSlot4
 * marks byte 1 of the entry behind the producer index. */
extern u8            D_801EB5B1[]; /* @source 0x801EB5B1 @kind unknown */
extern volatile u8   uiRingTail; /* @source 0x801EC328 @kind unknown */
extern u8            uiWorkHeadState[]; /* @source 0x80148330 @kind unknown */
extern u8            selectionCursor; /* @source 0x801462E5 @kind unknown */
extern u8            selectionSubstate; /* @source 0x801462E6 @kind unknown */
extern BattleSelectionAction battleSelectionActionTable[]; /* @source 0x800B65FC @kind table */
extern volatile u16  localReadyFlags; /* @source 0x801462E8 @kind unknown */
/* Shared pending-battler bitset read by raiseFlag4PendingBits; the
 * sibling lifts at 0x801DE1B0 and 0x801DE1?? set and clear one bit per
 * battler index. */
extern u16           pendingBattlerBitset; /* @source 0x801463C2 @kind unknown */
extern volatile BattleLocalWork partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern BattleStatusSlots battlerStatusSlotTable[]; /* @source 0x80145F7E @kind unknown */
typedef struct BattleActiveRecord {
  u8 status;
  u8 unk_01[3];
  u32 flags;
  u8 unk_08[0x138];
} BattleActiveRecord;

typedef struct BattleReserveRecord {
  u8 status;
  u8 unk_01[3];
  u32 flags;
  u8 unk_08[0x110];
} BattleReserveRecord;

extern BattleActiveRecord battleActiveRecordState[]; /* @source 0x80145FB0 @kind unknown */
extern u8  battlerWorkRecordsTable[]; /* @source 0x801EB2E8 @kind unknown */
extern BattleReserveRecord enemyReserveStatusState[]; /* @source 0x801EB72C @kind unknown */
extern u8  actionSlotTargetState[]; /* @source 0x801EC337 @kind unknown */
extern u8  actionSlotSelectorTable[]; /* @source 0x801EC33B @kind unknown */
extern u8  actionTargetSignTable[]; /* @source 0x801EC357 @kind unknown */
extern u8  actionTargetIndexTable[]; /* @source 0x801EC390 @kind unknown */
extern u8  actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind unknown */
extern volatile u8             D_80146329; /* @source 0x80146329 @kind unknown */
extern volatile u8             actingBattlerWorkIndex; /* @source 0x80146374 @kind unknown */
extern u8                      battleState; /* @source 0x80146375 @kind unknown */
extern volatile s8   secondaryCountdownHighState; /* @source 0x80145558 @kind unknown */
extern volatile s16  averageBonusState; /* @source 0x801EC2EE @kind unknown */
extern volatile u8   damageTargetIndexState; /* @source 0x80146394 @kind unknown */
extern BattleSelectionPointers selectionRecordPointerState; /* @source 0x8014639C @kind data */
extern volatile u16  battleStateCode; /* @source 0x801463C0 @kind unknown */
extern u16 selectionLowerRateState; /* @source 0x801EC2F2 @kind unknown */
extern u16 selectionUpperRateState; /* @source 0x801EC312 @kind unknown */
extern u8 selectionActionPercentTable[]; /* @source 0x801CA71B @kind unknown */
extern u8 elementModifierSelectorTable[]; /* @source 0x80145F34 @kind unknown */
extern u8 modifierSelectorLowTable[]; /* @source 0x80145F35 @kind unknown */
extern u8 modifierSelectorMidTable[]; /* @source 0x80145F36 @kind unknown */
extern u8 modifierSelectorHighTable[]; /* @source 0x80145F37 @kind unknown */
extern u8 partyCurrentHpTable[]; /* @source 0x80145F18 @kind unknown */
/* Halfwords of the same 0x140-byte party-work record read by applyPendingBattleDamage
 * (+0x02, +0x04, +0x0A). Each address is its own symbol for the reason given
 * on the stateApplyPartyTemplate band below: the original encodes the access as
 * `lui %hi(SYM); addu at,at,index*0x140; op %lo(SYM)(at)`. */
extern u8 partyLearnedLevelTable[]; /* @source 0x80145F1A @kind unknown */
extern u8 partySpillThresholdTable[]; /* @source 0x80145F1C @kind unknown */
extern u8 partyMaxHealthTable[]; /* @source 0x80145F22 @kind unknown */
extern u8 partyStatusFlagsTable[]; /* @source 0x80145F10 @kind unknown */
extern u8 battlerKindTable[]; /* @source 0x80145F12 @kind unknown */
extern u8 battleWorkRecordBase[]; /* @source 0x80145F04 @kind unknown */
/* Party-slot position/colour band maintained by stateApplyPartyTemplate. Every address is
 * its own symbol: the original encodes each access as `lui %hi(SYM);
 * addu at,at,offset; op %lo(SYM)(at)`, which a raw address expression would
 * assemble as `addu at,offset,at`. */
extern u8 characterLevelTable[]; /* @source 0x80145F1E @kind unknown */
extern u8 partyMaxHpTable[]; /* @source 0x80145F20 @kind unknown */
extern u8 partyVerticalPositionTable[]; /* @source 0x80145F24 @kind unknown */
extern u8 partyDefenseStatTable[]; /* @source 0x80145F26 @kind unknown */
extern u8 partyRankingValueTable[]; /* @source 0x80145F28 @kind unknown */
extern u8 partyBandThresholdTable[]; /* @source 0x80145F2A @kind unknown */
extern u8 battleWorkAdjustmentFields[]; /* @source 0x80145F44 @kind unknown */
extern u8 partyOffsetSourceTable[]; /* @source 0x80145F46 @kind unknown */
extern u8 partyMidOffsetState[]; /* @source 0x80145F48 @kind unknown */
extern u8 partyTailOffsetState[]; /* @source 0x80145F4A @kind unknown */
/* Work-field band read by adjustBattleWorkValues's case 4 at one base
 * and displacements -0x280/-0x140. The field's gameplay role is unresolved. */
extern u8 battleCalculationInputAdjustment[]; /* @source 0x801461CA @kind unknown */
/* Shared 0x20-byte party-slot template read by stateApplyPartyTemplate. */
extern u8 partySlotTemplate[]; /* @source 0x801EBEF0 @kind unknown */
extern u8 enemyElementScaleTable[]; /* @source 0x801EB6E4 @kind unknown */
extern u8 enemyModifierLowTable[]; /* @source 0x801EB6E5 @kind unknown */
extern u8 enemyModifierMiddleTable[]; /* @source 0x801EB6E6 @kind unknown */
extern u8 enemyModifierHighTable[]; /* @source 0x801EB6E7 @kind unknown */
extern u8 enemyRecordNameTable[]; /* @source 0x801EB6A4 @kind unknown */
extern u8 enemyXDeltaTable[]; /* @source 0x801EB712 @kind unknown */
extern u8 enemyYDeltaTable[]; /* @source 0x801EB713 @kind unknown */
extern u8 enemyHpTable[]; /* @source 0x801EB6C4 @kind unknown */
/* Field addresses of the 0x118-byte local panel record written by
 * setupClassPanelRecord and read by applyPendingBattleDamage. Every field address is its own
 * symbol: the original encodes each access as `lui %hi(SYM); addu at,at,record
 * byte offset; op %lo(SYM)(at)`, which a raw address expression assembles as
 * `addu at,offset,at`. */
extern u8 localPanelSubtypeTable[]; /* @source 0x801EB6AD @kind unknown */
extern u8 localPanelModeTable[]; /* @source 0x801EB6AE @kind unknown */
extern u8 enemyStatusModeTable[]; /* @source 0x801EB6AF @kind unknown */
extern u8 localPanelParamTable[]; /* @source 0x801EB6B0 @kind unknown */
extern u8 enemyStatusFlagTable[]; /* @source 0x801EB6B2 @kind unknown */
extern u8 enemyDisplayedStatTable[]; /* @source 0x801EB6B4 @kind unknown */
extern u8 enemyDisplayedExpTable[]; /* @source 0x801EB6B6 @kind unknown */
extern u8 enemyTemplateValueTable[]; /* @source 0x801EB6B8 @kind unknown */
extern u8 enemyTemplateBlockTable[]; /* @source 0x801EB6BC @kind unknown */
extern u8 enemyAuxResourceTable[]; /* @source 0x801EB6C6 @kind unknown */
extern u8 enemyDropItemTable[]; /* @source 0x801EB6C8 @kind unknown */
extern u8 enemyMaxHpTable[]; /* @source 0x801EB6D0 @kind unknown */
extern u8 enemyAuxResetTable[]; /* @source 0x801EB6D2 @kind unknown */
extern u8 enemyTemplateStatTable[]; /* @source 0x801EB6F4 @kind unknown */
extern u8 enemyTemplateModifierTable[]; /* @source 0x801EB6F6 @kind unknown */
extern u8 enemyTemplateScaleTable[]; /* @source 0x801EB6F8 @kind unknown */
extern u8 enemyTemplateOffsetTable[]; /* @source 0x801EB6FA @kind unknown */
extern u8 enemyTemplateFlagTable[]; /* @source 0x801EB6FF @kind unknown */
extern u8 enemyTemplateTypeTable[]; /* @source 0x801EB700 @kind unknown */
extern u8 enemyTemplateModeTable[]; /* @source 0x801EB701 @kind unknown */
extern u8 enemyTemplateGradeTable[]; /* @source 0x801EB702 @kind unknown */
extern u8 enemyTemplateRankTable[]; /* @source 0x801EB703 @kind unknown */
extern u8 enemyTemplateTierTable[]; /* @source 0x801EB704 @kind unknown */
extern u8 enemyTemplateStageTable[]; /* @source 0x801EB705 @kind unknown */
extern u8 enemyTemplateChainTable[]; /* @source 0x801EB706 @kind unknown */
extern u8 enemyTemplateTailTable[]; /* @source 0x801EB707 @kind unknown */
extern u8 panelClassCodeTable[]; /* @source 0x801EB720 @kind unknown */
extern u8 panelClassTraitTable[]; /* @source 0x801EB721 @kind unknown */
extern u8 enemyReserveFlagState[]; /* @source 0x801EB72D @kind unknown */
extern u8 enemyMarkCountTable[]; /* @source 0x801EB742 @kind unknown */
extern u8 enemyInputCountTable[]; /* @source 0x801EB743 @kind unknown */
extern u8 selectionPassCountTable[]; /* @source 0x801EB744 @kind unknown */
/* Local panel entry list read by compactPanelEntryList: count byte plus 4-byte entries. */
extern u8 panelEntryCountState; /* @source 0x801EB5A8 @kind unknown */
extern BattleLocalPanelEntry localPanelEntryTable[]; /* @source 0x801ED9B0 @kind unknown */
/* Kind byte of the 0x118-byte local panel record selected by an entry's owner
 * index (same record base the BATTLE_LOCAL_PANEL_* accessors describe). */
extern BattleLocalPanelRecord localPanelRecordTable[]; /* @source 0x801EB6AC @kind unknown */
extern s16 sentinelModifierTable[]; /* @source 0x800B494C @kind unknown */
extern s16 noneModifierTable[]; /* @source 0x800B495C @kind unknown */
extern s16 elementModifierTable[]; /* @source 0x800B496C @kind unknown */
extern s16 negatedScaleTable[]; /* @source 0x800B497C @kind unknown */
extern u8            dragonFormCode; /* @source 0x801463C9 @kind unknown */
extern volatile u8   battleTargetCode; /* @source 0x80146384 @kind unknown */
extern volatile u8   battlerWorkIndexCopy; /* @source 0x801463CA @kind unknown */
extern volatile u8   battleTargetCodeCopy; /* @source 0x801463CB @kind unknown */
extern volatile BattleSelectionFlags selectionKindFlagsTable[]; /* @source 0x801CA718 @kind unknown */
extern volatile BattleSelectionKind selectionKindMaskTable[]; /* @source 0x801CA71C @kind unknown */
extern u8 battlerKindMaskTable[]; /* @source 0x801C90EB @kind unknown */
extern volatile u8   notePanelRunState; /* @source 0x8014837B @kind unknown */
extern volatile u8   bateUiState; /* @source 0x8014839F @kind unknown */
extern volatile u8   battleEffectModeState; /* @source 0x801483C3 @kind unknown */
extern volatile u8   selectionSubstepState; /* @source 0x80148597 @kind unknown */
extern volatile u8   panelPresetStepState; /* @source 0x801485BB @kind unknown */
typedef struct BattleSelectionState {
  u8  first;
  u8  unk_01;
  u8  unk_02;
  u8  unk_03;
  s16 unk_04;
  s16 unk_06;
  u8  unk_08;
  u8  unk_09;
  u8  unk_0A;
  u8  unk_0B;
  u8  unk_0C;
  u8  unk_0D;
  u8  unk_0E[6];
  s16 unk_14;
  u8  unk_16[0x56];
  u8  field_6C;
} BattleSelectionState;

extern BattleSelectionState battleSelectionState; /* @source 0x80148570 @kind unknown */
extern u8 selectionStreamSpanState; /* @source 0x80148571 @kind unknown */
extern u8 selectionStreamPhaseState; /* @source 0x80148572 @kind unknown */
extern u8 selectionStreamState; /* @source 0x80148573 @kind unknown */
extern s16 panelBandX; /* @source 0x80148574 @kind unknown */
extern s16 panelBandY; /* @source 0x80148576 @kind unknown */
extern u8 panelResetSpanState; /* @source 0x80148595 @kind unknown */
extern u8 panelResetStepState; /* @source 0x80148596 @kind unknown */
extern u16 panelSavedXState; /* @source 0x80148598 @kind unknown */
extern u16 panelSavedYState; /* @source 0x8014859A @kind unknown */
extern u8 panelResetTargetState; /* @source 0x8014859C @kind unknown */
extern u8 panelResetOriginState; /* @source 0x8014859D @kind unknown */
extern u8 panelResetDeltaState; /* @source 0x8014859E @kind unknown */
extern u8 panelResetGateState; /* @source 0x8014859F @kind unknown */
extern u8 panelResetMaskState; /* @source 0x801485A0 @kind unknown */
extern u8 panelResetTailState; /* @source 0x801485A1 @kind unknown */
extern u8 selectionBandPhaseState; /* @source 0x80148578 @kind unknown */
extern u8 selectionBandOffsetState; /* @source 0x80148579 @kind unknown */
extern u8 selectionGroup; /* @source 0x8014857A @kind unknown */
extern u8 selectionScroll; /* @source 0x8014857B @kind unknown */
extern u8 selectionStateCursor; /* @source 0x8014857C @kind unknown */
extern u8 selectionCursorSentinelState; /* @source 0x8014857D @kind unknown */
extern s16 selectionRowSavedState; /* @source 0x80148580 @kind unknown */
extern s16 selectionSlotFlagState; /* @source 0x80148584 @kind unknown */
extern u8 selectionRowLimitState; /* @source 0x801485DD @kind unknown */
extern volatile u8 selectionPanelModeState; /* @source 0x801485DE @kind unknown */
extern volatile u8   panelTransitionModeState; /* @source 0x801485DF @kind unknown */
extern volatile u16  panelModeCodeState; /* @source 0x801485E0 @kind unknown */
extern volatile u16  viewScaleState; /* @source 0x8014932E @kind unknown */
extern volatile u16  panelOriginYState; /* @source 0x801485E2 @kind unknown */
extern s16 gridRowOffsetState; /* @source 0x801485C8 @kind unknown */
extern s16 gridColumnOffsetState; /* @source 0x801485CA @kind unknown */
extern s16 gridTargetRowState; /* @source 0x801485EC @kind unknown */
extern s16 gridTargetColumnState; /* @source 0x801485EE @kind unknown */
extern u8 activeGridCellTable[][4]; /* @source 0x80145500 @kind unknown */
extern u8 gridCellStagingTable[][4]; /* @source 0x80145518 @kind unknown */
/* Index-3 row of the 3-byte saved group/scroll/cursor table based at
 * 0x801454F4 (see BATTLE_SELECTION_SAVED_GROUP). Declared as named symbols
 * because the original encodes each read as a `%hi`/`%lo` pair. */
/* 3-byte saved group/scroll/cursor rows indexed by three times the active
 * message slot (initSelectionGridBand). Same table as the index-3 symbols below. */
extern u8 selectionGridBandTable[]; /* @source 0x801454F4 @kind table */
extern u8 clutBank; /* @source 0x80144952 @kind unknown */
extern u8 savedGroup; /* @source 0x801454FD @kind unknown */
extern u8 savedScroll; /* @source 0x801454FE @kind unknown */
extern u8 savedCursor; /* @source 0x801454FF @kind unknown */
extern u8 cursorVisibleFlagState; /* @source 0x80148624 @kind unknown */
extern volatile u8   panelColumnCountState; /* @source 0x80148626 @kind unknown */
extern volatile u8   menuArmModeState; /* @source 0x80148627 @kind unknown */
extern volatile s16  panelCursorXState; /* @source 0x80148628 @kind unknown */
extern volatile u16  panelCursorYState; /* @source 0x8014862A @kind unknown */
extern volatile u8   menuRaisedFlagState; /* @source 0x8014862E @kind unknown */

/* Shared primitive cursor (PsyQ SDK, owned by the main exe). */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* PsyQ SDK primitive arena bookkeeping shared with appendRenderPrim. */
extern u8 framePageIndexState; /* @source 0x80143D44 @kind unknown */
extern u8 renderCellTable[]; /* @source 0x80142CC4 @kind unknown */

/* Reference cell read as two s16 values by renderLinkCellPackets. */
extern s16 cellRefXState; /* @source 0x80149320 @kind unknown */
extern s16 cellRefYState; /* @source 0x80149322 @kind unknown */

/* PsyQ SDK primitive setup helpers called by this target.
 * SetSprt8 / SetSemiTrans are declared by <libgpu.h> (via bof3/psyq.h);
 * appendRenderPrim is a game primitive-append helper (lifted in exe/slus_004.22). */
void appendRenderPrim(u32 ot_index, u32 primitive_size);
/* Panel-slot primitive/text helpers owned by the main EXE (0x8014xxxx).
 * Argument widths come from drawBattlePanelSlots's live original bytes: the two
 * coordinate arguments are zero-extended to u16 for drawFramedTexturedPanel and
 * sign-extended to s16 for drawSpriteRecordTable. drawEncodedTextAt stays declared by
 * <gpu/prim.h> (s32, s32, s32, u32, u32). */
void drawFramedTexturedPanel(u16 arg0, u16 arg1, s32 arg2, s32 arg3, s32 arg4, u8 arg5); /* @source 0x801AE3F0 */
void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, s32 arg3); /* @source 0x801AF390 */
/* INFERRED: 0x8014E3A0 is reached only from enterSelectionWhenReady, which passes the
 * literal 0x1B in $a0; the callee itself lives outside this target, so the
 * parameter is modelled as an engine action id. Promotion needs the EXE-side
 * body of 0x8014E3A0. */
void func_8014E3A0(u32 action);
void battle_stage_attack_name_message(s32 slot_index, s32 queue_kind);
u8   battle_resolve_selection_slot(u32 family_id);
void battle_queue_frontend_cue(u32 cue_id);
u32  battle_resolve_frontend_resource(u16 resource_id);
void battle_stage_selection_ring_record(u32 slot_index, u32 record_kind,
                                        u32 resource_handle);
u32  battle_decode_repeatable_input(u16 input_mask);
u8*  battle_resolve_selection_kind_table(u32 source_slot, u32 group_index,
                                         u32 table_kind);
u8   battle_selection_kind_is_blocked(void);
void battle_reset_local_task_slot(void);
void battle_stage_message_resource(void* message_slot);
u8   battle_result_uses_empty_slot(void);
u8   battle_local_panel_slot_has_entry(volatile u8* battler, u32 slot_index);
void battle_copy_local_panel_rule_entry(volatile u8* battler,
                                        volatile u8* panel_rule);
void battle_set_local_panel_slot_active(volatile u8* battler, u32 slot_index,
                                        u32 active_state);
u16  battle_resolve_secondary_choice_resource(u32 group_index, u32 choice_id);
u8   battle_try_commit_secondary_choice(u32 panel_kind, u32 zero_arg,
                                        u32 group_index, u32 choice_id);
void                           resetStateWhenUnlocked(void);
void                           dispatchLocalHandlerPair(void);
void                           setFieldAdvanceStep(void);
void                           stateCountdownApplyPending(void);
void                           dispatchSelectionPair(void);
void                           setupRecordStateAdvance(void);
void                           raiseFlag4PendingBits(void);
void                           pollReadyInvokeHelper(void);
void                           resetStateWhenUnlocked2(void);
void __attribute__((noinline)) runSelectionPanelTasks(void);
u8                             checkBattlerMaskPresent(u16 required_mask);
u32                            appendUniqueGroupSlots(u8 group, u8 slot);
void                           compactPanelEntryList(void);
void                           storeIndexedDamageResult(void);
void                           storeNegatedScaledValue(void);
void                           storeNegatedSelection(void);
void                           func_8009E500(void);
void                           setSelectedBattlerFlag(void);
void                           stateValueRollRejected(void);
/* Damage modifier at 0x800A2880: the first argument is the 0x80146374 selection
 * byte, which the decoded body never reads; every call site passes the 0x80146394
 * battler byte second and the selected action's power byte third, and the fourth
 * argument selects the element table consulted for that power. */
s16  mathScaledDamageRoll(u8 selection_index, u8 battler_index, u16 base_value,
                   u8 element_flag);
s32  passesBattlerPairGate(u8 battler_index, u8 value);
s16  mathSumElementResistance(u8 battler_index, u16 element_mask);
s32  queryElementModifierNone(u8 battler_index, u32 flags);
s16  queryElementModifierSentinel(s32 battler_index, s32 selection_mask);
s32  mathNegatedScaleRoll(u32 unused, u8 selector);
void func_800A31E0(u8 selection_kind, u16 input_mask);
s32  querySelectionChance(s32 battler_index, s32 selection_kind);
/* Selection roll: forwards (battler_index & 0xFF, selection_mask & 0x1FF) to
 * queryElementModifierSentinel and returns a 0/1 success flag; its first parameter is not read
 * by the decoded body at 0x800A3B6C. */
s32  func_800A3B6C(s32 arg0, s32 battler_index, s32 selection_mask);
/* Selection roll at 0x800A3C9C: the 0x800B496C modifier-table twin of
 * querySelectionChance (identical body apart from its callee). Its first parameter is
 * not read by the decoded body; the second selects the battler (& 0xFF) and the
 * selection mask is the halfword of the 0x14-byte row 0x801CA71C[battleStateCode].
 * Returns a 0/1 success flag. */
s32  func_800A3C9C(s32 arg0, s32 battler_index);
u16  stateClearStatusBits(u8 battler_index, u16 flags);
void stateRefreshFlagStatus(void);
void claimOwnerSlotsRow(void);
void dispatchModeHandlerPass(void);
void setupBattlerActiveSlots(void);
void func_800A9BD8(u8 battler_index);
void clampBattleModifier(s16 delta, s32 index);
s32  querySelectionRollClamp(u8 index);
u8   querySelectionClampIndexed(u8 index);
u8   resetSelectionApplyInput(s32 input_mask);
/* @source 0x801DB524 */
u8   checkBattlerInactiveFlag4000(u8 arg0);
s16  func_800A4294(s32 kind);
void stateApplyPartyTemplate(void);
/* Selection-grid initialiser called by the confirm-selection substate step
 * setupSelectionGridSubstate (0x80096FBC): rebuilds the
 * 0x80148570 grid band from the active message-slot work record. */
void initSelectionGridBand(void);
void setupMode104ArmWork(void);
void adjustBattleWorkValues(void);
void setupActionTargetSlot(s16 target_index, u8 battler_index);
void drawBattleLocalPanel(void);
void drawBattlePanelSlots(s16 base_x, s16 base_y);
void func_800B0F9C(void);
void func_800B1728(void);
void advancePanelXClamp(void);
void advancePanelXClamp2(void);
void retreatPanelXNeg170(void);
void advancePanelXTo17(void);
void advancePanelXClamp3(void);
void func_800B25C0(void* panel);
void func_800B2C90(void* panel);
void func_800B3AE8(void* panel);
void renderOptionPanelRow(s16 arg0, s16 arg1, u8 arg2);
void stateFlag2000StoreDoubled(void);
u8   querySelectionApplyInput(s32 input_mask);
s16  resolveBattlerDamageAmount(u8 arg0, u8 arg1, u32 arg2);
/* The cursor helper reads the two coordinates. Its original body overwrites
 * incoming $a2/$a3 before use; a caller's live substate is not an argument. */
void drawCursorMarker(u16 arg0, u16 arg1, s32 arg2);

/* Shared work-record submitter; stateClearStatusBits hands it the battler record base
 * it stages in the scratchpad work cell. */
void submitBattleRecord(void *arg0); /* @source 0x80196718 */
/* Status-word consumer called by stateClearStatusBits with the status word it has just
 * stored; the call site loads it with `lhu` and sets no other argument. */
void func_801DDAB4(u16 status);
/* Panel box pass called first by drawBattleLocalPanel with the panel origin at
 * +0x04/+0x06 (signed halfwords) and the size bytes at +0x08/+0x09. */
void func_800B06F4(s16 x, s16 y, u8 width, u8 height);
void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2, const void *arg3); /* @source 0x8014FF0C */
/* SLUS imports with reviewed original ASM bodies and executable callers.
 * The halfword operation uses a signed low-halfword delta and a 999 cap.
 * The byte operation clears sign-bit sums before its 100 cap. Both truncate
 * before testing, so neither is universal mathematical saturation.
 * INFERRED: These preserved signatures do not resolve parameter-width or
 * return-type questions. Both original bodies produce a return value. */
void func_801DE94C(s32 arg0, s32 arg1);
void func_80158E20(void);
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
u32  resolveTextHandle(u32 arg0); /* @source 0x801502D0 */
void func_801DE8C0(u8 arg0, u8 arg1, u32 arg2);
u8   queryAvailableBattlerSlot(s32 arg0);
void clearQueuedSlotState(void);
void checkLocalReadySequence(void);
u32  claimFreeActionSlot(u32 arg0, u32 arg1);
void submitSlotScriptEvent(s32 arg0);

#define BATTLE_ACTIVE_SELECTION_SLOT_PTR activeSelectionSlotState
#define BATTLE_ACTIVE_MESSAGE_SLOT_PTR   PSX_REF(volatile void*, 0x801ebf08u)
#define D_801EBF08_PTR                   ((Unk801EBF08*)battleMessageSlotState)
#define BATTLE_CURRENT_BATTLER_PTR       PSX_REF(volatile u8*, 0x801eb4e8u)
#define BATTLE_SELECTION_SLOT_SUBSTATE_TABLE                                   \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b43c0u)
#define BATTLE_SELECTION_CONFIRM_SUBSTATE_TABLE                                \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b43ecu)
#define BATTLE_SELECTION_RESULT_SUBSTATE_TABLE                                 \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b43f4u)
#define BATTLE_SELECTION_FINALIZE_SUBSTATE_TABLE                               \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b4408u)
#define BATTLE_SELECTION_SECONDARY_SUBSTATE_TABLE                              \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b4450u)
#define BATTLE_SELECTION_RING_FLAG(index)                                      \
  PSX_REF(volatile u8, 0x801eb5b1u + ((index) * 8u))
#define BATTLE_SELECTION_RING_HANDLE(index)                                    \
  PSX_REF(volatile u32, 0x801eb5b4u + ((index) * 8u))
#define BATTLE_SELECTION_SAVED_GROUP(index)                                    \
  PSX_REF(volatile u8, 0x801454f4u + ((index) * 3u))
#define BATTLE_SELECTION_SAVED_SCROLL(index)                                   \
  PSX_REF(volatile u8, 0x801454f5u + ((index) * 3u))
#define BATTLE_SELECTION_SAVED_CURSOR(index)                                   \
  PSX_REF(volatile u8, 0x801454f6u + ((index) * 3u))
#define BATTLE_SELECTION_KIND_FLAGS(kind)                                      \
  PSX_REF(volatile u8, 0x801ca718u + ((kind) * 0x14u))
#define BATTLE_SELECTION_KIND_MASK(kind)                                       \
  PSX_REF(volatile u16, 0x801ca71cu + ((kind) * 0x14u))
#define BATTLE_SELECTION_KIND_NAME_ID(kind)                                    \
  PSX_REF(volatile u16, 0x801ca71eu + ((kind) * 0x14u))
#define BATTLE_SECONDARY_GROUP_TABLE(index)                                    \
  PSX_REF(volatile u8*, 0x801c893cu + ((index) * 4u))
#define BATTLE_SELECTION_PANEL_FLAGS(index)                                    \
  PSX_REF(volatile u32, 0x80145fb4u + ((index) * 0x140u))
#define BATTLE_LOCAL_PANEL_RULE(class_id, slot_index)                          \
  PSX_PTR(volatile u8, (0x800e407cu + ((u32)(class_id) * 0x88u) +              \
                        ((u32)(slot_index) * 0x10u)))
#define BATTLE_PANEL_SLOT_KIND(slot_index)                                     \
  PSX_REF(volatile u8, 0x80145f12u + ((u32)(slot_index) * 0x140u))
#define BATTLE_PANEL_SLOT_MASK(kind)                                           \
  PSX_REF(volatile u8, 0x801c90ebu + ((u32)(kind) * 0x18u))
#define BATTLE_LOCAL_PANEL_OWNER_KIND(index)                                   \
  PSX_REF(volatile u8, 0x801eb6acu + ((u32)(index) * 0x118u))
/* Unknown bytes of the 0x118-byte local panel record selected by the index.
 * Declared as named symbols (not raw constants): the original encodes each store
 * as one symbolic addend plus the scaled index, which a volatile/raw-constant
 * access would materialize into a pooled `lui`+`ori` base instead. */
#define BATTLE_LOCAL_PANEL_UNK_6E(index)                                       \
  enemyXDeltaTable[((u32)(index) * 0x118u)]
#define BATTLE_LOCAL_PANEL_UNK_6F(index)                                       \
  enemyYDeltaTable[((u32)(index) * 0x118u)]
#define BATTLE_LOCAL_PANEL_ENTRY(index)                                        \
  PSX_REF(volatile BattleLocalPanelEntry, 0x801ed9b0u + ((u32)(index) * 4u))

/* Fixed-address bases, tables, and rodata pointers. The raw literals live only
 * here; function bodies reference these named accessors. */
#define BATTLE_GAME_RAM_BASE PSX_PTR(volatile u8, 0x80140000u)
#define BATTLE_LOCK_RAM_BASE PSX_PTR(volatile u8, 0x80150000u)
#define BATTLE_SELECTION_TABLE_BASE                                            \
  PSX_PTR(const volatile BattleSelectionHandler, 0x800b0000u)
#define BATTLE_MODIFIER_TABLE      PSX_PTR(volatile s16, 0x800b493cu)
#define BATTLE_UNK_80148570_BASE   PSX_PTR(volatile u8, 0x80148570u)
#define BATTLE_UNK_801485DC        PSX_REF(volatile u8, 0x801485dcu)
#define BATTLE_UNK_801485DD        PSX_REF(volatile u8, 0x801485ddu)
#define BATTLE_UNK_801485DE        PSX_REF(volatile u8, 0x801485deu)
#define BATTLE_UNK_80148656        PSX_REF(volatile u8, 0x80148656u)
/* UNREVIEWED: the "palette" names below come from the partial lift
 * drawBattlePanelSlots and are not proven. Original bytes at 0x800b6d20/0x800b6d28/
 * 0x800b6d30 are the ASCII string run "1"/"0"/"Data"/"Pick"/"Best"
 * continuing battleApParamStrings (0x800b6d1c, "AP"), inside the reviewed
 * pointer/string-table region (reviewed.rz: Cd 0x2D0C @ 0x800B43B8).
 * Rename only with evidence from a matched drawBattlePanelSlots. */
#define BATTLE_PALETTE_TABLE       PSX_PTR(volatile u16, 0x800b6d30u)
#define BATTLE_PALETTE_ROW_28      PSX_PTR(volatile void, 0x800b6d28u)
#define BATTLE_PALETTE_ROW_20      PSX_PTR(volatile void, 0x800b6d20u)
/* @kind: string (map symbol: battleApParamStrings) — "AP" label + params string run. */
#define BATTLE_UNK_800B6D1C        PSX_PTR(volatile u32, 0x800b6d1cu)
/* @kind: string (map symbol: battlePanelIndexFormat) — "%2d" battler-index format. */
#define BATTLE_UNK_80096A04        PSX_PTR(volatile void, 0x80096a04u)
#define BATTLE_UNK_80145AD4        PSX_PTR(volatile u16, 0x80145ad4u)
#define BATTLE_SCRATCHPAD_PTR      SPAD_PTR_SLOT(u8, 0x44u)
#define BATTLE_PLAYER_BATTLER_BASE PSX_PTR(volatile u8, 0x80145e90u)

extern volatile u8 panelBandEnableState; /* @source 0x801485B8 @kind unknown */
extern u8 panelBandSpanState; /* @source 0x801485B9 @kind unknown */
extern u8 panelBandStepState; /* @source 0x801485BA @kind unknown */
extern s16 panelStartXState; /* @source 0x801485BC @kind unknown */
extern u16 panelStartYState; /* @source 0x801485BE @kind unknown */
extern u8 panelPresetOffsetState; /* @source 0x801485C2 @kind unknown */
extern u8 panelPresetMaskState; /* @source 0x801485C3 @kind unknown */
extern u8 panelConfigValueState; /* @source 0x801485C4 @kind unknown */
extern u8 panelBandIndexState; /* @source 0x801485C5 @kind unknown */
extern u32 panelBandPointerState; /* @source 0x801485D8 @kind unknown */
extern u8 shopWorkBlockState; /* @source 0x80148656 @kind unknown */
extern u8 panelBandState[]; /* @source 0x800B6F50 @kind unknown */
extern u8 groupSlotTable[]; /* @source 0x800B4EB0 @kind table */
extern volatile u8 panelClearFlagState; /* @source 0x801485DC @kind unknown */

/* @source 0x800B6D1C @kind unknown */
extern u8 battleApParamStrings;

/* @source 0x80096A04 @kind unknown */
extern u8 battlePanelIndexFormat;

/* @source 0x800969C4 @kind table */
extern BattleWorkStateDispatchTable battleWorkStateHandler;

/* Second four-entry work-state handler table, dispatched by
 * callBattleWorkState2; only entry 0 (0x800AE82C) differs. */
/* @source 0x800969D4 @kind table */
extern BattleWorkStateDispatchTable battleWorkStateHandler2;

extern u8 D_801462EC; /* @source 0x801462EC @kind unknown */
/* Initialised battler-record counter: func_800ABCE0 raises it once per record
 * it initialises, and setupBattlerActiveSlots resets
 * it and publishes the total into the countdown below. */
extern u8 D_801462F2; /* @source 0x801462F2 @kind unknown */
extern u8 remainingBattlerCountState; /* @source 0x801462F3 @kind unknown */

/* The eight 12-byte slot records of D_801463DC, read by
 * setupBattlerActiveSlots and filled by the battle
 * setup passes: the leading byte marks an active slot, the second indexes the
 * 0x88-byte identity records at battlerIdentityTable, and the words at 0x04 and 0x08 are
 * the pair func_800ABCE0 forwards to sampleMapHeight. */
typedef struct BattleSlotRecord {
  u8  active;
  u8  identity;
  u8  unk_02[2];
  u32 word_04;
  u32 word_08;
} BattleSlotRecord;

extern BattleSlotRecord D_801463DC[]; /* @source 0x801463DC @kind table */
extern s16 renderCellXState; /* @source 0x8014930A @kind unknown */
extern s16 renderCellYState; /* @source 0x8014930E @kind unknown */
extern u8 viewGateState; /* @source 0x80149332 @kind unknown */
extern s8 D_800B44C0[]; /* @source 0x800B44C0 @kind table */

typedef struct BattlePartyFlagRecord {
  u32 flags_00;
  u8  pad_04[0x13C];
} BattlePartyFlagRecord;

extern BattlePartyFlagRecord battlerFlagRecords[]; /* @source 0x80145FB8 @kind unknown */

/* Guard words read by mathScaledDamageRoll: the 0x10000 "takes no damage" word at
 * +0x00 and the 0x200 guard word at +0x04 of each record. Every address keeps
 * its own symbol because the original encodes each access as
 * `lui %hi(SYM); addu at,at,index; lw %lo(SYM)(at)`, which a raw address
 * expression would assemble as `addu at,index,at`. */
typedef struct BattlePartyGuardRecord {
  u32 unk_00;
  u32 unk_04;
  u8  unk_08[0x138];
} BattlePartyGuardRecord;

typedef struct BattleEnemyGuardRecord {
  u32 unk_00;
  u32 unk_04;
  u8  unk_08[0x110];
} BattleEnemyGuardRecord;

extern BattlePartyGuardRecord battlerGuardFlagTable[]; /* @source 0x80145FB4 @kind unknown */
extern BattleEnemyGuardRecord enemyGuardFlagsTable[]; /* @source 0x801EB730 @kind unknown */

/* Random damage-band table indexed by the three-bit roll in mathScaledDamageRoll;
 * eight signed halfwords directly above battleElementResistanceModifier. */
extern u16 damageBandTable[]; /* @source 0x800B492C @kind table */

/* Action records touched by stateClearStatusBits: the three words copied from the
 * 0x78-byte defence row land at +0x00..+0x08 and the status word this function
 * clears sits at +0x4C (party) or +0x4E (enemy) of the same record. The status
 * member is volatile because the original stores it and then reloads it. */
typedef struct BattlePartyActionRecord {
  u32 unk_00;
  u32 unk_04;
  u32 unk_08;
  u8  unk_0C[0x40];
  volatile u16 status;
  u8  unk_4E[0xF2];
} BattlePartyActionRecord;

typedef struct BattleEnemyActionRecord {
  u32 unk_00;
  u32 unk_04;
  u32 unk_08;
  u8  unk_0C[0x42];
  volatile u16 status;
  u8  unk_50[0xC8];
} BattleEnemyActionRecord;

/* Defence row copied by stateClearStatusBits, three words per 0x78-byte row. */
typedef struct BattleDefenceRow {
  u32 unk_00;
  u32 unk_04;
  u32 unk_08;
  u8  unk_0C[0x6C];
} BattleDefenceRow;

extern BattlePartyActionRecord sharedPositionXState[]; /* @source 0x80145EC4 @kind unknown */
extern BattleEnemyActionRecord enemyActionRecordTable[]; /* @source 0x801EB664 @kind unknown */
extern BattleDefenceRow slotTargetXTable[]; /* @source 0x801EC364 @kind unknown */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 @kind unknown */
extern u8 participantLookupPartyTable[]; /* @source 0x800B6C40 @kind unknown */
extern u8 participantLookupModeTable[]; /* @source 0x800B6C4C @kind unknown */
extern u8 alternateLookupPartyTable[]; /* @source 0x800B6C68 @kind unknown */
extern u8 alternateLookupModeTable[]; /* @source 0x800B6C74 @kind unknown */
extern u8 identityClassRowTable[]; /* @source 0x800E40CE @kind unknown */
extern u8 enemyClassIdTable[]; /* @source 0x801EB710 @kind unknown */

/* Enemy-work record (0x118 stride) flag word at 0x801EB734 (record + 0x08),
 * the +0x140 local-work counter byte at 0x80145FC9, the current action
 * pointer at 0x80146380 and the battle action dispatch tables. Referenced by
 * applyPendingBattleDamage. */
typedef struct BattleEnemyWordRecord {
  u32 word_00;
  u8  pad_04[0x114];
} BattleEnemyWordRecord;

extern BattleEnemyWordRecord enemyStatusFlagsTable[]; /* @source 0x801EB734 @kind unknown */
extern u8  partyDamageMultiplierState[]; /* @source 0x80145FC9 @kind unknown */
extern u8  damageMultiplierCountTable[]; /* @source 0x801EB745 @kind unknown */
extern u8* battleRecordPointerState; /* @source 0x80146380 @kind unknown */
extern u8  handlerIndexByState[]; /* @source 0x800B44F8 @kind unknown */
extern u8* actionDispatchIndexTable[]; /* @source 0x800B470C @kind unknown */
extern BattleSelectionHandler selectionActionHandlerTable[]; /* @source 0x800B471C @kind unknown */

#endif

extern u8 resistanceLowTable[]; /* @source 0x80145F2F @kind unknown */
extern u8 resistanceLowMidTable[]; /* @source 0x80145F30 @kind unknown */
extern u8 resistanceMidTable[]; /* @source 0x80145F31 @kind unknown */
extern u8 resistanceHighMidTable[]; /* @source 0x80145F32 @kind unknown */
extern u8 resistanceHighTable[]; /* @source 0x80145F33 @kind unknown */
extern u8 enemyElementFireTable[]; /* @source 0x801EB6DF @kind unknown */
extern u8 enemyElementIceTable[]; /* @source 0x801EB6E0 @kind unknown */
extern u8 enemyElementThunderTable[]; /* @source 0x801EB6E1 @kind unknown */
extern u8 enemyResistLowTable[]; /* @source 0x801EB6E2 @kind unknown */
extern u8 enemyResistHighTable[]; /* @source 0x801EB6E3 @kind unknown */
extern s16 battleElementResistanceModifier[]; /* @source 0x800B493C @kind table */

typedef struct BattleScanRecord {
  u8 kind;
  u8 unk_01[0x8B];
  u8 owner;
  u8 unk_8D[0x0B];
} BattleScanRecord;

extern BattleScanRecord ownerScanRecordTable[]; /* @source 0x8014688E @kind unknown */
