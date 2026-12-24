#ifndef EMI_BATTLE_03_INTERNAL_H
#define EMI_BATTLE_03_INTERNAL_H

#include "bof3/bof3.h"
#include "panel/task.h"
#include "battle/ability.h"
#include "battle/ram.h"

typedef void (*Battle03Handler)(void);
typedef void (*Battle03EnemyModeHandler)(s32 arg0);
typedef void (*Battle03ForwardingHandler)(u8* arg0, s16* arg1, s16* arg2,
                                         s16* arg3, s16* arg4, u8* arg5,
                                         s16* arg6, u8* selector);
typedef struct Battle03ForwardingTable {
  Battle03ForwardingHandler handlers[3];
} Battle03ForwardingTable;
typedef struct Battle03DispatchTable {
  Battle03Handler handlers[3];
} Battle03DispatchTable;
typedef struct Battle03FourDispatchTable {
  Battle03Handler handlers[4];
} Battle03FourDispatchTable;
typedef struct Battle03FiveDispatchTable {
  Battle03Handler handlers[5];
} Battle03FiveDispatchTable;
typedef struct Battle03EightDispatchTable {
  Battle03Handler handlers[8];
} Battle03EightDispatchTable;
typedef struct Battle03NineteenDispatchTable {
  Battle03Handler handlers[19];
} Battle03NineteenDispatchTable;
typedef struct Battle03SeventyDispatchTable {
  Battle03Handler handlers[110];
} Battle03SeventyDispatchTable;
/* Message view of the 12-byte battleDispatchSlots entries selected by state
 * byte +0x0A: a queued message stream pointer at +0x00 (consumed by
 * countMessageTokens) and a panel byte at +0x06 (the style-0x12 draw byte of
 * renderSlotMessagePanel). */
typedef struct Battle03SlotMessageView {
  u8* unk_00;
  u8  pad_04[2];
  u8  unk_06;
  u8  pad_07[5];
} Battle03SlotMessageView;

typedef struct Battle03LocalWork {
  u8  flags_00;
  u8  unk_01;
  u8  unk_02;
  u8  unk_03;
  u8  unk_04;
  u8  unk_05;
  u8  pad_06[2];
  u8  unk_08;
  u8  unk_09;
  u8  pad_0a[2];
  u32 unk_0c;
  s32 unk_10;
  u32 unk_14;
  u32 unk_18;
  s32 unk_1c;
  u32 unk_20;
  u8  pad_24[5];
  u8  unk_29;
  /* unk_2a is the enemy script flag byte that stateDeriveScriptFlag derives from the
   * script bit 0x80 of the mode-selected byte. */
  u8  unk_2a;
  u8  unk_2b;
  u8  pad_2c[8];
  s32 unk_34;
  s32 unk_38;
  u8  pad_3c[2];
  s16 unk_3e;
  u32 unk_40;
  s32 unk_44;
  u8  unk_48;
  u8  pad_49[0x14];
  /* +0x5D..+0x5F triple stepped by 0x10 in the scratch task tick at
   * 0x801E50C0 */
  u8  unk_5d;
  u8  unk_5e;
  u8  unk_5f;
  u8  pad_60[0x19];
  u8  unk_79;
  u8  pad_7a[6];
  u16 unk_80;
  /* unk_82 is the kind byte the damage resolver at 0x801DC044 compares against
   * the 0x13/0x17/0x33 and 0x16/0x35/0x40 sets and uses to select the
   * 0x801C90EB kind record stored in the scratchpad. */
  u8  unk_82;
  u8  pad_83[2];
  /* Identity triple tested by allLocalRecordsReady while unk_80 carries 0x4000. */
  u8  unk_85;
  u8  unk_86;
  u8  unk_87;
  u16 unk_88;
  u16 unk_8a;
  u8  unk_8c;
  u8  pad_8d[3];
  u16 unk_90;
  u16 unk_92;
  u8  pad_94[0xa];
  u8  unk_9e;
  u8  pad_9f[5];
  u8  unk_a4;
  u8  pad_a5[0x73];
  u8  unk_118;
  u8  unk_119;
  /* unk_11a is the packed counter value advanceRankedLocalCounter hands to
   * advanceCounterStorePacked together with the unk_122 counter index. */
  u16 unk_11a;
  /* unk_11c/unk_11e/unk_120 proven by the resetFlag80Countdown reset path */
  u16 unk_11c;
  u16 unk_11e;
  u8  unk_120;
  u8  unk_121;
  u8  unk_122;
  u8  unk_123;
  u32 unk_124;
  u32 unk_128;
  u8  pad_12c[8];
  u16 unk_134;
  u8  unk_136;
  u8  unk_137;
  u8  unk_138;
  u8  unk_139;
  u8  pad_13a[6];
} Battle03LocalWork;

typedef struct Battle03FlagRecord {
  u32 flags_00;
  u8  pad_04[0x13c];
} Battle03FlagRecord;

typedef struct Battle03SelectionKind {
  u16 mask_00;
  u8  pad_02[0x12];
} Battle03SelectionKind;

typedef struct Battle03LocalHalfRecord {
  u16 half_00;
  u8  pad_02[0x13e];
} Battle03LocalHalfRecord;

typedef struct Battle03RankEntry {
  s16 value;
  u16 index;
} Battle03RankEntry;

typedef struct Battle03LocalByteRecord {
  u8 byte_00;
  u8 pad_01[0x13f];
} Battle03LocalByteRecord;

typedef struct Battle03EnemyHalfRecord {
  u16 half_00;
  u8  pad_02[0x116];
} Battle03EnemyHalfRecord;

typedef struct Battle03EnemyWordRecord {
  u32 word_00;
  u8  pad_04[0x114];
} Battle03EnemyWordRecord;

typedef struct Battle03TemplateRecord {
  u32 words_00[41];
} Battle03TemplateRecord;

typedef struct Battle03EnemyWork {
  u8                       unk_00;
  u8                       unk_01;
  /* unk_02/unk_03/unk_04 proven by the resetFlag80Countdown reset path */
  u8                       unk_02;
  u8                       unk_03;
  u8                       unk_04;
  /* selectEnemyResult returns byte unk_05 in its default arm and tests halfword
   * unk_80 in cases 1 and 4. Both use the folded enemyReserveRecordsTable record base. */
  u8                       unk_05;
  u8                       pad_06[0x77];
  /* unk_7d is the enemy kind byte the damage resolver at 0x801DC044 compares
   * against 4 and 1 when the party attacker's kind selects a doubling. */
  u8                       unk_7d;
  /* unk_7e indexes the target mode pack table at 0x800B51F8; one two-bit
   * field of that entry becomes the target mode byte 0x80146375. */
  u8                       unk_7e;
  u8                       pad_7f;
  u16                      unk_80;
  /* unk_82/unk_fd proven by the advanceEnemyFlag40Countdown countdown path */
  u16                      unk_82;
  /* unk_84/unk_86 are the two halfword counters
   * accumulateEnemyTotals adds into the 0x8014632C and
   * 0x80146330 accumulators; the same step clears unk_84. */
  u16                      unk_84;
  u16                      unk_86;
  /* unk_88 proven by the pickEnemyTargetSlot slot-selection scan */
  u16                      unk_88;
  u8                       pad_8a[2];
  /* unk_8c is an eight-byte candidate run; the entry selected by rand() & 7 is
   * copied into unk_f6, the kind index of the 0x801CA718 kind table. */
  u8                       unk_8c[8];
  /* unk_94 proven by the initDeferredBattlerCountdown path */
  u16                      unk_94;
  u8                       pad_96[0xa];
  /* unk_a0 proven by the computePanelRatio ratio path */
  u16                      unk_a0;
  u8                       pad_a2[8];
  /* unk_aa below 2 forces the target mode byte 0x80146375 to 0 while
   * 0x801462E8 bit 0x4000 is set. */
  u16                      unk_aa;
  u8                       pad_ac[8];
  u8                       unk_b4;
  u8                       pad_b5[0x2b];
  u8                       unk_e0;
  u8                       pad_e1[3];
  Battle03EnemyModeHandler unk_e4;
  u16*                     unk_e8;
  u8                       pad_ec[4];
  u8                       unk_f0;
  u8                       pad_f1[4];
  u8                       unk_f5;
  /* unk_f6 indexes the selectionKindFlagsTable kind table in selectEnemyResult; the original
   * reads it as lhu %lo(D_801EB726)($at). */
  u16                      unk_f6;
  /* unk_f8/unk_fa/unk_fc proven by the resetFlag80Countdown reset path */
  u16                      unk_f8;
  u16                      unk_fa;
  u8                       unk_fc;
  u8                       unk_fd;
  u8                       pad_fe[2];
  u32                      unk_100;
  u32                      unk_104;
  u8                       pad_108[0xa];
  u8                       unk_112;
  u8                       pad_113;
  u8                       unk_114;
  u8                       unk_115;
  u8                       pad_116[2];
} Battle03EnemyWork;

typedef struct Battle03QueuedSlot {
  u8  unk_00;
  u8  unk_01;
  u8  pad_02[3];
  u8  unk_05;
  u8  unk_06;
  u8  pad_07[2];
  u8  unk_09;
  u8  pad_0a[2];
  s32 unk_0c;
  s32 unk_10;
  u8  pad_14[4];
  s32 unk_18;
  s32 unk_1c;
  u8  pad_20[0x14];
  s32 unk_34;
  s32 unk_38;
  s16 unk_3a;
  u8  pad_3c[0x38];
  u32 unk_74;
} Battle03QueuedSlot;

/* The 0x74-byte record image copied from a partyWorkRecordTable work record into a
 * queuedSlotStoreTable slot-store entry by copySelectedWorkQueued; the original
 * moves it as one block. */
typedef struct Battle03SlotBody {
  u32 words_00[29];
} Battle03SlotBody;

typedef struct Battle03SlotStore {
  /* unk_01..unk_06 and unk_0b are initialized by copySelectedWorkQueued
   * after the 0x74-byte body copy. */
  u8  unk_00;
  u8  unk_01;
  u8  unk_02;
  u8  unk_03;
  u8  unk_04;
  u8  unk_05;
  u8  unk_06;
  u8  pad_07[2];
  u8  flag_09;
  u8  pad_0a;
  u8  unk_0b;
  u8  pad_0c[0x22];
  /* unk_2e/unk_30 proven by the storeScratchHalvesEntry position stores. */
  u16 unk_2e;
  u16 unk_30;
  u8  pad_32[2];
  u32 unk_34;
  u32 unk_38;
  u32 unk_3c;
  u8  pad_40[8];
  /* unk_48/unk_5d/unk_5e/unk_5f are the late entry bytes cleared for every
   * slot by resetAllQueuedSlots, matching the single-entry clearQueuedSlotState. */
  u8  unk_48;
  u8  pad_49[0x14];
  u8  unk_5d;
  u8  unk_5e;
  u8  unk_5f;
  u8  pad_60[0x14];
  u32 ptr_74;
} Battle03SlotStore;

typedef struct Battle03SpritePrimitive {
  u8  pad_00[4];
  u8  r0;
  u8  g0;
  u8  b0;
  u8  pad_07;
  s16 x0;
  s16 y0;
  s16 unk_0c;
  s16 unk_0e;
} Battle03SpritePrimitive;

typedef struct Battle03UiRingEntry {
  u8  unk_00;
  u8  unk_01;
  u8  pad_02[2];
  u32 unk_04;
} Battle03UiRingEntry;

extern volatile AbilityObject       ABILITY_OBJECTS[]; /* @source 0x801CA70C @kind unknown */
extern volatile u8                  localBattlerCount; /* @source 0x801462F0 @kind unknown */
extern volatile u16                 averageBonusState; /* @source 0x801EC2EE @kind unknown */
extern Battle03TemplateRecord       characterRecordTable[]; /* @source 0x80144968 @kind unknown */
extern volatile Battle03FlagRecord battlerFlagRecords[]; /* @source 0x80145FB8 @kind unknown */
extern volatile Battle03LocalHalfRecord partyRankingValueTable[]; /* @source 0x80145F28 @kind unknown */
extern volatile Battle03EnemyHalfRecord enemyThresholdValues[]; /* @source 0x801EB6D8 @kind unknown */
extern volatile Battle03EnemyWordRecord enemyStatusFlagsTable[]; /* @source 0x801EB734 @kind unknown */
extern s32                          damageVarianceScales[]; /* @source 0x801EAFA0 @kind unknown */
extern s16                          damagePercentages[]; /* @source 0x801EAFC0 @kind unknown */
extern volatile u16                 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind unknown */
extern u16                          frontEndGate; /* @source 0x80143F04 @kind unknown */
/* @source 0x80143F00 @kind unknown — shared u16 added to 0x2AB to select the
 * EMI stream slot started by audioEmiStreamLoader. */
extern u16                          D_80143F00;
extern s32                          workPositionXState; /* @source 0x80143F24 @kind unknown */
extern s32                          workPositionYState; /* @source 0x80143F28 @kind unknown */
extern u8                           battleStateFlags; /* @source 0x80146328 @kind unknown */
extern u8                           D_80146329; /* @source 0x80146329 @kind unknown */
/* @source 0x80146854 @kind unknown — shared EMI loader state byte whose 0x20
 * bit audioEmiStreamLoader raises before starting a stream slot;
 * the same bit gates the staged transfer slots in the EXE-side
 * stageEmiTransferSlot. */
extern u8                           emiLoaderState;
/* Shared front-selector primary state byte (0x80146874) and secondary
 * sub-state byte (0x80146875) of the main-RAM front-end state machine; written
 * by this target's battle hook requestFrontSelector.
 * @source 0x80146874 @kind unknown
 */
extern u8                           D_80146874;
/* @source 0x80146875 @kind unknown */
extern u8                           D_80146875;
/* @source 0x80145029 @kind unknown — shared EXE front-end selection index byte;
 * audioSelectionEmiStream reads it and selects the 0x80181EB8
 * entry with it. */
extern u8                           frontSelection;
/* @source 0x80146855 @kind unknown — first staged byte of the emiLoaderState EMI
 * loader state record; audioSelectionEmiStream copies it from
 * the selected 0x80181EB8 entry. */
extern u8                           loaderPrimaryEffectState;
/* @source 0x80146856 @kind unknown — second staged byte of the same EMI loader
 * state record. */
extern u8                           loaderSecondaryEffectState;
/* @source 0x801463B0 @kind unknown
 * audioSelectionEmiStream publishes the selected stream slot here.
 * Retained code at 0x801D1E60 sets a timer to 14 at the same address
 * and decrements it at 0x801D2A60. */
extern u16                          streamSlotOrTimer;
/* @source 0x80181EB8 @kind table — runtime-filled 4-byte-stride front-end
 * selection records: the EMI stream slot at +0x00 and the two staged effect
 * bytes at +0x02/+0x03. audioSelectionEmiStream re-materialises
 * the base for each access, so the three cells stay flat symbols. */
extern u16                          audioSelectionRecordsTable[];
/* @source 0x80181EBA @kind table */
extern const u8                     D_80181EBA[];
/* @source 0x80181EBB @kind table */
extern const u8                     D_80181EBB[];
extern u8                           commandStripGateState; /* @source 0x80144955 @kind unknown */
extern const u8                     modeEventIdsTable[]; /* @source 0x801D0C98 @kind unknown */
extern u32                          battleTurnCounterState; /* @source 0x801463D0 @kind unknown */
extern u8                           remainingBattlerCountState; /* @source 0x801462F3 @kind unknown */
extern u8                           battleTargetCode; /* @source 0x80146384 @kind unknown */
/* Two-bit entry pack indexed by record byte +0x7E; the original reaches it
 * symbol-relative (lui $at,%hi(X) + addu $at,$at,index + lbu %lo(X)($at)), so it
 * is bound as a symbol rather than as a fixed-address macro. */
extern u8                           D_800B51F8[]; /* @source 0x800B51F8 @kind unknown */
extern u8                           selectedActorIndexState; /* @source 0x801462F4 @kind unknown */
/* Seven per-actor countdown bytes 0x801462FC..0x80146302; the group-queue cursor
 * at 0x80146303 abuts the array's end. */
extern u8                           actorCountdownTable[]; /* @source 0x801462FC @kind unknown */
extern Battle03Handler              battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Battle03Handler              battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern u8                           groupQueueTable[]; /* @source 0x801462F6 @kind unknown */
extern u8                           groupQueueCursor; /* @source 0x80146303 @kind unknown */
extern PanelTask* battlePanelRoot; /* @source 0x80148648 @kind unknown */
extern Battle03LocalWork           *D_1F800044; /* @source 0x1F800044 @kind bss */
extern Battle03Handler              queueFlagHandlers[]; /* @source 0x801EB210 @kind unknown */
extern Battle03Handler              defaultClassHandlers[]; /* @source 0x801EB27C @kind unknown */
/* dispatchEnemyModeHandlers loads both symbolic bases before the loop.
 * @source 0x801EB294 @kind unknown */
extern const volatile Battle03Handler enemyDefaultModeHandlers[];
/* @source 0x801EB298 @kind unknown */
extern const volatile Battle03Handler enemyAlternateModeHandlers[];
extern Battle03Handler              localStateResetHandlers[]; /* @source 0x801EB258 @kind unknown */
extern u16                          scriptEventIds[]; /* @source 0x801EB09C @kind unknown */
extern Battle03Handler              enemyStateResetHandlers[]; /* @source 0x801EB46C @kind unknown */
extern u8                           battlerWorkRecordsTable[]; /* @source 0x801EB2E8 @kind unknown */
extern u8                           frontScriptData[]; /* @source 0x801EB288 @kind unknown */
/* Actor-keyed cast-voice countdown tables read by the countdown arming entry of
 * the 0x801EB224 cast-voice class table: 0x801463C9 selects one and the local
 * work record byte +0x79 the other. Each is reached symbol-relative (`lui
 * $at,%hi(X)` + `addu $at,$at,index` + `lbu %lo(X)($at)`), so both bind as flat
 * symbols the same way the enemyPanelBiasSelector family binds the enemyReserveRecordsTable record
 * bytes. */
extern u8                           D_801EB230[]; /* @source 0x801EB230 @kind unknown */
extern u8                           D_801EB23C[]; /* @source 0x801EB23C @kind unknown */
extern Battle03LocalWork            partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
/* Fields of the partyWorkRecordTable local work record selected by panel byte +0x0A in
 * applyPanelHpOffsets: byte +0x08, halfword +0x2E, halfword +0x30 and byte +0x79. The
 * original reaches each with its own 32-bit displacement (`lui $at,%hi(X)` +
 * `addu at,at,offset` + load `%lo(X)(at)`), so they are bound as flat symbols
 * the same way the enemyPanelBiasSelector family binds the enemyReserveRecordsTable record bytes. */
extern u8                           recordGameModeTable[]; /* @source 0x80145E98 @kind unknown */
extern u8                           recordPosXTable[]; /* @source 0x80145EBE @kind unknown */
extern u8                           recordPosYTable[]; /* @source 0x80145EC0 @kind unknown */
extern u8                           workRecordField79Table[]; /* @source 0x80145F09 @kind unknown */
/* Bytes +0x7A and +0x119 of the same 0x140-stride record, read by the phase-2
 * local arm of buildRankingList. The original reaches both with `lui $at,%hi(X)` +
 * `addu at,at,index*0x140` + `lbu %lo(X)(at)` instead of a shared record base, so
 * they join the flat-symbol family above; +0x119 is volatile because the arm
 * re-reads it after the value store. */
extern volatile Battle03LocalByteRecord partyRollThresholdTable[]; /* @source 0x80145F0A @kind unknown */
extern volatile Battle03LocalByteRecord battleSetupModeState[]; /* @source 0x80145FA9 @kind unknown */
extern volatile u8 inputRecordFlagTable[]; /* @source 0x80144974 @kind unknown */
extern volatile u8 characterRecordHpTable[]; /* @source 0x8014497C @kind unknown */
extern volatile u8 characterAbilityLevelTable[]; /* @source 0x8014497E @kind unknown */
extern volatile u8 characterThresholdTable[]; /* @source 0x80144980 @kind unknown */
extern Battle03DispatchTable panelHandlersTable; /* @source 0x801D0FE0 @kind table */
extern volatile u8 partyStatusFlagsTable[]; /* @source 0x80145F10 @kind unknown */
extern volatile u8 partyCurrentHpTable[]; /* @source 0x80145F18 @kind unknown */
/* Halfword 0x80145F26 (offset 0x0E of the partyCurrentHpTable field block, which sits at
 * +0x88 of a 0x140-stride partyWorkRecordTable local work record): the original folds the
 * zero-extended load (`lhu %lo(sym)($at)`), so the symbol stays non-volatile. */
extern u8 partyDefenseStatTable[]; /* @source 0x80145F26 @kind unknown */
extern volatile u8 partyLearnedLevelTable[]; /* @source 0x80145F1A @kind unknown */
extern volatile u8 partySpillThresholdTable[]; /* @source 0x80145F1C @kind unknown */
extern volatile u8 partyMaxHpTable[]; /* @source 0x80145F20 @kind unknown */
/* Halfword and byte of the same 0x140-stride record (+0x92 and +0x9E) that the
 * 0x800-flagged status path of submitBattlerStartStream copies
 * into partyLearnedLevelTable and partySpillThresholdTable. */
extern u8 partyMaxHealthTable[]; /* @source 0x80145F22 @kind unknown */
extern u8 D_80145F2E[]; /* @source 0x80145F2E @kind unknown */
extern u8 characterIndexTable[]; /* @source 0x80145FCC @kind unknown */
extern volatile u16           frontModeGate; /* @source 0x80143C40 @kind unknown */
extern volatile u16           GAME_FRONT_PAD_STATE; /* @source 0x80145AA8 @kind unknown */
extern u8                     D_801462E0; /* @source 0x801462E0 @kind unknown */
extern volatile u8            D_8014832E; /* @source 0x8014832E @kind unknown */
extern Battle03LocalWork* volatile publishedWorkRecordState; /* @source 0x80146250 @kind unknown */
extern u8                           D_80146254; /* @source 0x80146254 @kind unknown */
extern const volatile u16 workEffectIds[]; /* @source 0x801EAFD0 @kind table */
extern Battle03LocalWork*          D_1F800044; /* @source 0x1F800044 @kind bss */
extern volatile u8* battleWork; /* @source 0x1F800044 @kind unknown */
extern u8*          g_PrimCursor; /* @source 0x8014598C @kind bss */
extern u8           D_80145AD4[]; /* @source 0x80145AD4 @kind unknown */
extern const char   decimalGlyphBlankStrings[]; /* @source 0x801D0C70 @kind rodata */
extern const char   decimalGlyphValueStrings[]; /* @source 0x801D0C74 @kind unknown */
extern const char   textDecimalWidthFormat[]; /* @source 0x801D0C78 @kind rodata */
extern Battle03FiveDispatchTable activeDispatchHandlersTable; /* @source 0x801D0C84 @kind table */
extern u8           D_801462E1[]; /* @source 0x801462E1 @kind unknown */
extern const u8     rankThresholds[][6]; /* @source 0x801EAF88 @kind table */
extern Battle03NineteenDispatchTable activeSlotHandlersTable; /* @source 0x801D0CD0 @kind unknown */
extern Battle03QueuedSlot* volatile queuedSlotState; /* @source 0x801EC2E0 @kind unknown */
extern Battle03FourDispatchTable    advanceWorkExtentTick; /* @source 0x801D0CC0 @kind table */
extern Battle03SlotStore            queuedSlotStoreTable[]; /* @source 0x801EC330 @kind unknown */
extern Battle03LocalWork            localWorkRecordsBf20[]; /* @source 0x801EBF20 @kind unknown */
/* 0x140-stride battle status records paired with the local work records; bit 0
 * of word 0 is cleared for the first three records by queueEligibleWorkRecord
 * and tested by checkWorkStatusPair. */
extern Battle03FlagRecord            battleLocalStatusArray[]; /* @source 0x801EC048 @kind unknown */
/* @kind: bss (map symbol: uiRingHead) — UI ring consumer index. */
extern u8                            uiRingHead; /* @source 0x801EBF04 */
extern u8                            panelRingGuardState; /* @source 0x801EC2E4 */
/* @kind: bss (map symbol: uiRingEntries) — 16-entry UI ring of (byte, byte, word) triples. */
extern volatile Battle03UiRingEntry uiRingEntries[]; /* @source 0x801EB5B0 */
/* @kind: bss (map symbol: uiRingTail) — UI ring producer index. */
extern volatile u8                   uiRingTail; /* @source 0x801EC328 */
extern u8                            D_801462E5; /* @source 0x801462E5 */
extern u8                            selectedBattlerIndexState; /* @source 0x801462EE @kind unknown */
extern volatile u8                   battleSelectionGate; /* @source 0x801462EF @kind unknown */
/* stepEffectOscillator raises the factor while selectionEffectFalling is
 * zero and lowers it when the flag is one. stateEnemySelectionEffect and
 * updateSelectionEffectFactor copy it to offsets +0x02 through +0x04
 * of the 12-byte D_80145BD4 records. */
extern u8                            selectionEffectFactor; /* @source 0x80146308 @kind unknown */
/* The original codegen keeps the latch load unextended (`lbu` straight into the
 * compare) while the oscillating byte above is masked, so the latch is the plain
 * non-volatile view: a volatile view forces a redundant `andi` on that load. */
extern u8                            selectionEffectFalling; /* @source 0x80146304 @kind unknown */
/* Ranked owner list: buildRankingList publishes the selected owner ids here and
 * advanceRankedLocalCounter walks entries [rankingCursor - 1, rankingCount). Kept as the plain
 * byte spelling because the exact callers index it through its address
 * (`(&rankedOwnerListTable)[index]`), which an array declaration would make a
 * pointer-to-incomplete-array use. */
extern u8                            rankedOwnerListTable; /* @source 0x8014630C @kind unknown */
extern u8                            D_8014864C; /* @source 0x8014864C @kind unknown */
extern u8                            fieldRecordIndexTable[]; /* @source 0x80181B10 @kind unknown */
/* The pair is bound as two symbols because the original storeScratchHalvesEntry reads
 * both bytes at one 2-byte stride and reaches them as separate symbol
 * relocations; a single array with a `+ 1` addend keeps one shared base-address
 * pseudo that forces an 8-byte stack frame (asm-diff vars= 8 versus vars= 0). */
extern u8                            scratchDeltaXTable[]; /* @source 0x80181D98 @kind unknown */
extern u8                            scratchDeltaYTable[]; /* @source 0x80181D99 @kind unknown */
extern Battle03FlagRecord            battlerGuardFlagTable[]; /* @source 0x80145FB4 @kind unknown */
extern u8*                           activeSelectionSlotState; /* @source 0x801EB4D8 @kind unknown */
extern volatile u8*                  dispatchSlot; /* @source 0x801EB4DC @kind unknown */
extern volatile Battle03LocalWork*   battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern Battle03EightDispatchTable    queuedSlotHandlersTable; /* @source 0x801D0ED4 @kind unknown */
extern Battle03FiveDispatchTable     queuedEntryHandlersTable; /* @source 0x801D0EF4 @kind table */
extern u8                           D_801462EC; /* @source 0x801462EC @kind unknown */
extern Battle03SeventyDispatchTable longSlotHandlersTable; /* @source 0x801D0D1C @kind unknown */

void integrateMotionVector(void);
extern Battle03EightDispatchTable   panelStateHandlersTable; /* @source 0x801D0F80 @kind unknown */
extern Battle03FiveDispatchTable   dimGreenPrimitivesZigzag; /* @source 0x801D0F44 @kind unknown */
extern Battle03FiveDispatchTable    modePhaseHandlersTable; /* @source 0x801D0F58 @kind unknown */
extern Battle03FiveDispatchTable    previewResultHandlersTable; /* @source 0x801D0F6C @kind table */
extern Battle03DispatchTable        slotTilesHandlersTable; /* @source 0x801D0F20 @kind unknown */

Battle03LocalWork *queryLocalWorkKind(u8 arg0);

s16 scalePercentClamp999(s32 arg0, s32 arg1);
extern Battle03DispatchTable        slotColorsHandlersTable; /* @source 0x801D0F2C @kind unknown */
extern Battle03DispatchTable        completionHandlersTable; /* @source 0x801D0F38 @kind table */
extern Battle03DispatchTable        panelClampHandlersTable; /* @source 0x801D0FA0 @kind unknown */
extern Battle03DispatchTable        renderModeBands; /* @source 0x801D0FAC @kind unknown */
extern Battle03DispatchTable        updatePrompt; /* @source 0x801D0FB8 @kind unknown */
extern Battle03DispatchTable        panelMessageHandlersTable; /* @source 0x801D0FC4 @kind unknown */
extern Battle03FourDispatchTable    panelFieldHandlersTable; /* @source 0x801D0FD0 @kind table */
extern Battle03ForwardingTable      panelForwardingHandlers0fec; /* @source 0x801D0FEC @kind table */
extern Battle03DispatchTable        panelStripHandlersTable; /* @source 0x801D0FF8 @kind table */
extern Battle03FourDispatchTable    panelRingStateHandlers; /* @source 0x801D1004 @kind table */
extern u8*            equipmentCategoryIdsTable[]; /* @source 0x801C893C @kind unknown */
extern u32*           triggerPointerTable[]; /* @source 0x800B6178 @kind unknown */
extern u8*            equipmentCategoryMarksTable[]; /* @source 0x801C8950 @kind unknown */
extern Battle03Handler localSelectionHandlers[]; /* @source 0x801EB154 @kind unknown */
extern Battle03Handler scratchTimerHandlers[]; /* @source 0x801EB15C @kind unknown */
extern Battle03Handler alternateSubstateHandlers[]; /* @source 0x801EB218 @kind unknown */
extern Battle03Handler workStepHandlers[]; /* @source 0x801EB3B0 @kind unknown */
extern Battle03EnemyWork          enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind unknown */
/* Unknown bytes of the 0x118-byte enemyReserveRecordsTable record read by renderShadowedSlotStatus. The
 * original encodes each of them as its own 32-bit displacement (`lui $at,%hi(X)`
 * + `addu at,at,index*0x118` + load `%lo(X)(at)`), so they are bound as flat
 * symbols the same way battle15 binds the enemyXDeltaTable/enemyYDeltaTable pair. */
extern u8  enemyPanelBiasSelector[]; /* @source 0x801EB638 @kind unknown */
extern u8  enemyPanelXTable[]; /* @source 0x801EB65E @kind unknown */
extern u8  enemyPanelYTable[]; /* @source 0x801EB660 @kind unknown */
extern u8  enemyXDeltaTable[]; /* @source 0x801EB712 @kind unknown */
extern u8  enemyYDeltaTable[]; /* @source 0x801EB713 @kind unknown */
extern Battle03Handler defaultClassHandler; /* @source 0x801EB188 @kind unknown */
/* Kind-keyed byte table read by armScratchTimerPair with the current local work
 * record's kind byte +0x79 as its index. The original reaches it
 * symbol-relative (`lui $at,%hi(X)` + `addu $at,$at,index` + `lbu
 * %lo(X)($at)`), so it is bound as a symbol beside the defaultClassHandler handler
 * rather than as a fixed-address macro. */
extern const u8 workKindTimers[]; /* @source 0x801EB18C @kind unknown */
/* armScratchTimerPair indexes this table by dragonFormCode. The table
 * starts 0x0C bytes after workKindTimers in the same run. */
extern const u8 dragonFormTimers[]; /* @source 0x801EB198 @kind unknown */
extern Battle03Handler battleModeRunners[]; /* @source 0x801EACD4 @kind unknown */
extern Battle03Handler battlerStartHandlers[]; /* @source 0x801EACE8 @kind unknown */
extern Battle03Handler loaderSetupHandlers[]; /* @source 0x801EACF4 @kind unknown */
extern Battle03Handler fixedCueHandlers[]; /* @source 0x801EAD00 @kind unknown */
extern Battle03Handler activeBattlerHandlers[]; /* @source 0x801EAD0C @kind unknown */
extern Battle03Handler battlerSnapshotHandlers[]; /* @source 0x801EAD20 @kind unknown */
extern Battle03Handler localSubmissionHandlers[]; /* @source 0x801EB1B4 @kind unknown */
extern Battle03Handler copyOrEffectsHandlers[]; /* @source 0x801EB1BC @kind unknown */
extern Battle03Handler pendingEffectHandlers[]; /* @source 0x801EB1D4 @kind table */
extern Battle03Handler localEventHandlers[]; /* @source 0x801EB1F4 @kind unknown */
extern Battle03Handler motionBranchHandlers[]; /* @source 0x801EB3E4 @kind unknown */
extern Battle03Handler scratchMotionHandlers[]; /* @source 0x801EB3EC @kind table */
extern Battle03Handler offsetMotionHandlers[]; /* @source 0x801EB3F4 @kind table */
/* Handler table for the scratch work byte +0x02 dispatch in stateAdvanceSlotCountdown; the
 * original reaches it symbol-relative (`lui $at,%hi(slotCountdownHandlers)` +
 * `lw %lo(slotCountdownHandlers)($at)`), so it is bound as its own table beside the byte
 * +0x03 table at 0x801EB3F4. */
extern Battle03Handler slotCountdownHandlers[]; /* @source 0x801EB3FC @kind unknown */
extern Battle03Handler effectOrAllocationHandlers[]; /* @source 0x801EB404 @kind unknown */
extern Battle03Handler clearOrSelectionHandlers[]; /* @source 0x801EB40C @kind unknown */
extern Battle03Handler enemyActionHandlers[]; /* @source 0x801EB424 @kind unknown */
extern Battle03Handler motionSubstateHandlers[]; /* @source 0x801EB430 @kind unknown */
extern Battle03Handler motionIntegrationHandlers[]; /* @source 0x801EB444 @kind unknown */
extern Battle03Handler enemyCueHandlers[]; /* @source 0x801EB460 @kind unknown */
extern Battle03Handler workDecayHandlers[]; /* @source 0x801EB478 @kind unknown */
extern void             D_801492B8; /* @source 0x801492B8 @kind unknown */
extern u8               D_801EB000[]; /* @source 0x801EB000 @kind unknown */
/* @source 0x801EB05B @kind unknown — battle message text at the 0xD-stride row 7
 * of the D_801EB000 table; consumed as the queued-event message argument. */
extern u8               criticalMessage[];
/* @source 0x801EB068 @kind unknown — the 0xD-stride row 8 sibling of criticalMessage. */
extern u8               luckyStrikeMessage[];
/* Panel correction bytes selected by the partyWorkRecordTable local work record bytes
 * +0x08/+0x79 read by applyPanelHpOffsets; the original reaches each with its own
 * displacement, so they are bound as two flat symbols the same way the
 * enemyPanelBiasSelector family binds the enemyReserveRecordsTable record bytes. */
extern u8               panelXOffsets[]; /* @source 0x801EB0B0 @kind unknown */
extern u8               panelYOffsets[]; /* @source 0x801EB0B1 @kind unknown */
/* Y deltas of the queued-slot position pairs recomposed by deriveQueuedDrawPosition: the
 * first-three-record table pair is selected by record byte +0x79 and the enemy
 * class byte at 0x801EB710 selects the 0x88-byte enemyClassBiasTable row. Each is bound as
 * its own flat symbol because the original reaches them symbol-relative. */
extern u8               partyLowDeltaTable[]; /* @source 0x801EB108 @kind unknown */
extern u8               partyHighDeltaTable[]; /* @source 0x801EB109 @kind unknown */
extern u8               enemyClassIdTable[]; /* @source 0x801EB710 @kind unknown */
extern u8               enemyClassBiasTable[]; /* @source 0x800E40CB @kind unknown */
extern volatile u8      battleDispatchSlots[]; /* @source 0x801EB4F0 @kind unknown */
/* @source 0x801EB4F4 @kind table — the message view of the 12-byte
 * battleDispatchSlots entries read by renderSlotMessagePanel: the original reaches the
 * message pointer at the base and the panel byte at +0x06 of that base, so the
 * table is bound at its own address the same way the enemyPanelBiasSelector family binds
 * the enemyReserveRecordsTable record bytes. */
extern Battle03SlotMessageView slotMessages[];
extern s8               D_801EB4F2; /* @source 0x801EB4F2 @kind unknown */
extern volatile u8  battleDispatchStep; /* @source 0x801462E2 @kind unknown */
extern volatile u16 BATTLE_GLOBAL_HALF_62E8; /* @source 0x801462E8 @kind unknown */
extern volatile u8  enemyHandlerMode; /* @source 0x801462EA @kind unknown */
extern u8  damageNegationThresholdState; /* @source 0x801EC303 @kind unknown */
extern volatile u8  BATTLE_GLOBAL_BYTE_62F3;
extern volatile u32 dispatchContextState; /* @source 0x801459F0 @kind unknown */

void initializeDisplayWork(void);
void stateQueuedSlotReady(void);
extern volatile u8  actingBattlerIndex; /* @source 0x80146374 @kind unknown */
/* @source 0x8014932C @kind unknown — shared 16-bit channel the queued-slot
 * fade handlers accumulate by the slot word +0x0C: the fade-out handler at
 * 0x801E65F8 adds it and its 0x801E64B4 twin subtracts it. */
extern volatile u16 D_8014932C;
/* @source 0x80149333 @kind unknown — mode byte the same fade handlers publish
 * as 2, seven bytes above the channel above. */
extern u8           D_80149333;
extern volatile u8  battleEffectModeState; /* @source 0x801483C3 @kind unknown */
extern u8           actingBattlerIndexState; /* @source 0x80146374 @kind unknown */
extern u8           battleActionModeState; /* @source 0x80146375 @kind unknown */
extern u16          battleKindState; /* @source 0x801463C0 @kind unknown */
extern volatile u8  battleActionMode; /* @source 0x80146375 @kind unknown */
extern volatile u8  flaggedActorMode; /* @source 0x801463BA @kind unknown */
extern volatile u16 BATTLE_GLOBAL_HALF_63C0; /* @source 0x801463C0 @kind unknown */
extern u8           modeDecrement; /* @source 0x801463C8 @kind unknown */
extern u8           dragonFormCode; /* @source 0x801463C9 @kind unknown */
/* @source 0x801463CD @kind unknown — trigger-table selector byte four bytes above
 * dragonFormCode, the second argument of the cast-voice trigger scan
 * (triggerPointerTable slot index) run by the 0x801EB224 entry 0 handler. */
extern u8           D_801463CD;
extern Battle03SelectionKind selectionKindMaskTable[]; /* @source 0x801CA71C @kind unknown */
/* @source 0x801CA718 @kind unknown — 0x14-stride kind-keyed byte four bytes below
 * the selectionKindMaskTable mask table; resolveLocalReadyFlags reaches it as its own displacement
 * (`lbu %lo(selectionKindFlagsTable)($at)`), so it is bound as a flat symbol. */
extern u8           selectionKindFlagsTable[];
extern volatile u8  rankingCursor; /* @source 0x80146322 @kind unknown */
extern volatile u8  rankingCount; /* @source 0x80146323 @kind unknown */
/* @source 0x80146324 @kind unknown — actor-phase byte read by
 * isBattlerActorEligible. */
extern u8           actorPhaseExclusion;
/* @source 0x80146325 @kind unknown — battle front-end gate byte; its bit 0x40
 * selects whether armActiveLocalUi and
 * setupUiFixedCue reset the selection effect before they initialize
 * the UI bundle. */
extern u8           D_80146325;
extern volatile u8  suppressionCountdown; /* @source 0x801463CE @kind unknown */
extern volatile u8  BATTLE_RANDOM_TABLE_AC58_DATA[]; /* @source 0x801EAC58 @kind unknown */
extern volatile u8  BATTLE_RANDOM_TABLE_AC78_DATA[]; /* @source 0x801EAC78 @kind unknown */
extern u8           func_8017E3D4(void);

void func_8014D290(void);
void queueUnprojectedActiveWork(void);
void dispatchQueuedScratch(void);
void callModePhaseHandler(void);
void copyQueuedScratchRun(void);
void func_8014D5F0(u8 arg0, u32 arg1, s32 arg2);
u16  func_8017A620(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8017A904(u32 arg0, s32 arg1);
void func_8017A9A4(u32 arg0);
void func_8017A9B8(u32 arg0);
u16  func_8017A6F0(s32 arg0, s32 arg1);
void func_8017AA6C(u32 arg0);
void func_8017AA80(u32 arg0);
void func_8017AA1C(void);
void func_8017E3F4(void* arg0, const void* arg1, ...);
void func_8017E364(void* arg0, const void* arg1);
void func_8017C2D8(u32 arg0, s32 arg1, s32 arg2, u16 arg3, s32 arg4);
void func_80158DB8(u8 arg0, u8 arg1);
void func_80158E20(void);
void func_80158E50(void);
s32  advanceFrontWorkSequence(void); /* @source 0x8014D978 */
u8   stepActiveWorkSequence(void);
void appendRenderPrim(u8 arg0, u8 arg1);
void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4);
/* @behavior draws the submitted text at the given signed coordinates with the
 * justification argument and the string passed as the last argument; the body
 * is not lifted in this target.
 * @source 0x8014FC90 */
void drawStyledTextRun(s16 arg0, s16 arg1, s32 arg2, u32 arg3, const u8* arg4);
u32  func_8014D8D4(u8 arg0);
u8   checkBattlerInactiveFlag4000(u8 arg0);
s32  testFlag400WhenEligible(u8 arg0);
u8   func_800A9304(u8 arg0);
u8   pickRandomLocalId(void);
u8   pickRandomEnemyId(void);
void stateClearStatusBits(u32 arg0, u32 arg1);
s16  mathSumElementResistance(u8 battler_index, u16 element_mask);
u8   func_800A3DF8(u32 arg0, u32 arg1);
void func_800A31E0(u32 arg0, u32 arg1);
void stateSetIndexedBit(u8 arg0);
void adjustBattleWorkValuesForMode(void);
void stateApplyPartyTemplate(void);
void func_800A9BD8(u8 arg0);
/* Owned by the SLUS address space; the band rebuild
 * rebuildLocalBandsField runs between its two band copies takes
 * no argument and returns nothing. Address @source 0x800AAA74 */
void func_800AAA74(void);
/* Owned by the SLUS address space (lifted as selectionSetupEnabled in
 * emi/battle/battle/15); the selection setup predicate
 * activatePanelTaskUnless asks for once the selected battler
 * reads inactive. Only its low return byte is consumed. Address
 * @source 0x80097EB8 */
u8   selectionSetupEnabled(void);
/* Owned by the SLUS address space (lifted as selectionSetupEnabledB in
 * emi/battle/battle/15); the second selection setup predicate of the same
 * handler. Address @source 0x8009AF7C */
u8   selectionSetupEnabledB(void);
/* Owned by the SLUS address space (asm span func_800A8F58 in
 * emi/battle/battle/15); only its low return byte is consumed, by the
 * default-class countdown handler submitRolledEffectAdvance and by the
 * local byte-2 handler callLocalSubmitRolled. */
u8   func_800A8F58(void);
/* Owned by the SLUS address space (boundary markBattlerTargetReady in emi/battle/battle/15);
 * the first parameter is the zero-extended battle byte battleTargetCode. */
void markBattlerTargetReady(u8 arg0);
/* Shared front-end startup helper run by this target's battle hook
 * requestFrontSelector (and by the sibling scenario, ui and
 * world targets); the sibling targets declare the same prototype. */
void startFrontendSession(void);
/* Frontend cue dispatcher reached from startScratchWorkTransform with the
 * constant 0x205; same family/shape as queueFrontendCue. */
void requestResourceSelector(u16 arg0);
/* Owned by the SLUS address space (selection/display effect helpers in the
 * 0x8015D3xx-0x8015D5xx front-end block); armActiveLocalUi and
 * setupUiFixedCue call both, the first with no arguments and the
 * second with the recorded constant quadruple 0/1/0x64/0x64 and 0/2/0x64/0x64. */
void func_8015D5D8(void);
void func_8015D300(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
void queueFrontendCue(u16 arg0);
void func_801636A0(u32 arg0, u32 arg1);
void rebuildFieldRecord(u32 arg0);
s32  submitPositionEffect(void* arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void submitBattleRecord(void* arg0);
void drawBattlePanelStrip(s32 arg0, s32 arg1);
u8   checkBattlerBlockedUnavailable(u32 arg0);
u8   shouldTriggerBattlerCountdown(u32 arg0);
void drawIconSpriteAt(u32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u32 arg5);
extern Battle03Handler localStateHandlers[]; /* @source 0x801EB120 @kind unknown */

void dispatchLocalStateTable(void);
void markPendingBit(u32 arg0);
void setupEventDispatchSlot(u8 arg0, u8 arg1, u8 arg2, u8 arg3, u32 arg4);
void copyBattlerNameText(u32 arg0);
extern u8 itemNameStrings[]; /* @source 0x801490D8 @kind unknown */
extern u8 battlerScriptFields[]; /* @source 0x801EB35C @kind unknown */

void submitEnemyScriptBlock(u32 arg0);
void initDeferredBattlerCountdown(u32 arg0);
u32  resolveTextHandle(u32 arg0);
void copyBoundedString(void* arg0, u32 arg1, u32 arg2);
void drawGlyphString(s16 arg0, s16 arg1, u32 arg2, void* arg3);
u32  claimFreeActionSlot(u32 arg0, u32 arg1);
void copySelectedWorkQueued(void);
void submitRolledEffectAdvance(void);
u8   pickWeightedLocalSlot(void);
s16  sampleMapHeight(s32 arg0, s32 arg1);

void setupAllLocalWork(void);
void runActiveLocalHandlers(void);
u8   localReadyOrHelper1(void);
u8   localReadyOrHelper2(void);
void setState8WhenReady(void);
void storeLocalReady2Result(void);
void resetScratchWorkRecord(void);
void forwardSelectedPresentationOffset(void);
void forwardSelectedEffectId(void);
void advanceLocalReadyState(void);
void callNextLocalHandler(void);
void armScratchTimerPair(void);
void callLocalSubmitRolled(void);
void copyScratchLocalWork(void);
void advanceSubstateAndForward(void);
extern Battle03Handler localSubstateHandlers[]; /* @source 0x801EB1E0 @kind unknown */

void dispatchLocalSubstate3Table(void);
void dispatchLocalState4Table(void);
void dispatchAltState3Table(void);
extern Battle03Handler castVoiceHandlers[]; /* @source 0x801EB224 @kind unknown */

void dispatchState2ClassTable(void);
extern Battle03Handler scratchEntryHandlers[]; /* @source 0x801EB26C @kind unknown */
extern Battle03Handler effectReadyHandlers[]; /* @source 0x801EB274 @kind unknown */

void dispatchState2EventTable(void);
void dispatchState2FollowupTable(void);
void dispatchDefaultClassTable(void);
void dispatchEnemyModeHandlers(void);
void stateEnemyTargetPublish(u8 arg0);
void pickTargetStoreGlobal(u8 arg0);
void setupUiBundleSlot(u8 arg0);
u8   resolveKindResultMode(void);
void statePendingPairsExcept(void);
void initUiBundleSlot2(u8 arg0);
void initUiBundle(u8 arg0);
void initUiBundleSlot4(u8 arg0);
void initUiBundleFixed(void);
u8   resolveLocalFlag800Countdown(void);
u8   advanceLocalFlag40Countdown(void);
u8   advanceEnemyFlag40Countdown(void);
u8   advanceLocalFlag20Countdown(void);
u8   advanceEnemyFlag20Countdown(void);
u8   resetFlag80Countdown(void);
u8   computeStatusEffectDelta(void);
void stateBattlerCountdownsRelease(void);
void drawBattlerStatusColumns(s32 arg0, s32 arg1);
void drawBattlerCountdownEntries(s16 arg0, s16 arg1);
void drawBattlerCountdownTile(u8 arg0, u16 arg1, u16 arg2, u16 arg3, u8 arg4, u8 arg5);
void renderBattlePanelMessage(s32 arg0, s32 arg1);
void drawBattleCommandStrip(u32 arg0);
void renderShadowedBattlerStatus(s32 arg0, s32 arg1, s32 arg2);
void drawBattlerStatusPanel(s32 arg0, s32 arg1, s32 arg2);
void renderShadowedBattlerHp(s32 arg0, s32 arg1, u8 arg2);
u8   markBattlersMeetingOpposing(void);
/* arg1 and arg3 are the coordinates/data the run consumes: both call sites in
 * the original sign-extend arg1 (`sll`/`sra` pair) and pass arg3 either as a
 * bare `lhu` or as the unsigned 0xFFFF constant (`ori`), so arg1 is signed and
 * arg3 unsigned; the `(u16)arg3` test against 0xffff in the body stays the
 * identity. */
void drawDecimalGlyphRun(s16 arg0, s16 arg1, u8 arg2, u16 arg3);
/* arg1 is the signed slot Y halfword: both call sites (renderQueuedSlotEntry and
 * renderRollDigitRun) sign-extend it in the original binary (`lh`) and the callee
 * stores only its low half, so the declaration stays signed to reproduce that
 * caller-side extension. */
void renderDecimalDigits(s32 arg0, s32 arg1, s32 arg2, u16 arg3);
extern s8  clutBank; /* @source 0x80144952 @kind unknown */
extern u16 clutPaletteTable[]; /* @source 0x80033A08 @kind table */
extern u16 quadCornerOffsets[]; /* @source 0x801EAD30 @kind table */
extern u16 tileDimensions[][2]; /* @source 0x801EAE50 @kind table */
/* Byte views of the per-command data drawBattleCommandStrip reads with one
 * 8-byte-scaled index: the signed strip anchor x halfword at 0x801EAEE8, the
 * unsigned anchor y halfword at 0x801EAEEA and the 8-byte label rows of
 * 0x801EAEB0 ("Atk", "Abl", "Use", "Exa", "Def", "Chg", "Esc"). The
 * original reaches each with its own symbol-relative base (`lui $at,%hi(X)` +
 * `addu $at,$at,index` + load `%lo(X)($at)`), so they bind as flat symbols the
 * same way the D_801EB230 family binds the partyWorkRecordTable record bytes. */
extern u8  D_801EAEE8[]; /* @source 0x801EAEE8 @kind data */
extern u8  D_801EAEEA[]; /* @source 0x801EAEEA @kind data */
extern u8  D_801EAEB0[]; /* @source 0x801EAEB0 @kind data */
/* Byte views of the 0x24-byte UI owner records scanned by canReuseUiOwner: every
 * record carries its mode byte at +0x33 and its kind byte at +0x3A, and the
 * scan reaches both with one 0x24-scaled index. */
extern u8  uiOwnerModeState[]; /* @source 0x80148333 @kind unknown */
extern u8  selectedBankIndexState[]; /* @source 0x8014833A @kind unknown */
/* Byte view of the kind byte at +0x7C of the 0x118-byte enemyReserveRecordsTable enemy work
 * records, reached by the canReuseUiOwner UI-slot reuse scan. */
extern u8  localPanelRecordTable[]; /* @source 0x801EB6AC @kind unknown */
/* Text pointer at +0x74 and mode byte at +0x7F of the same 0x118-byte
 * enemyReserveRecordsTable records, read by drawBattlerStatusPanel for the record
 * enemyReserveRecordsTable[panel index - 3]. Both fold onto the record base the original
 * reaches with one 0x118-scaled index, so they bind as flat byte views the
 * same way localPanelRecordTable does. */
extern u8  enemyRecordNameTable[]; /* @source 0x801EB6A4 @kind unknown */
extern u8  enemyStatusModeTable[]; /* @source 0x801EB6AF @kind unknown */
/* Panel correction bytes selected by the enemyReserveRecordsTable record byte +0x08 read by
 * renderShadowedSlotStatus; bound as two symbols because the original reaches each with its
 * own displacement. */
extern s8  panelEdgeBias; /* @source 0x801EAEA4 @kind unknown */
extern s8  panelDefaultBias; /* @source 0x801EAEA6 @kind unknown */
extern u8  uiByBattlerCount[]; /* @source 0x801EAF27 @kind unknown */
/* @source 0x801EAF2C @kind unknown — 4-byte texture-window rows {u, v, du, dv}
 * that renderSpriteQuad selects with the low byte of its arg2; the row is
 * reached once per field at the byte displacements +0x2c..+0x2f of the same
 * base, and the four rows of this overlay's table hold the signed texel offsets
 * {0x34, 0xf4, 4, 4}, {0x37, 0xf4, 0xfc, 4}, {0x34, 0xf7, 4, 0xfc} and
 * {0x37, 0xf7, 0xfc, 0xfc}. */
extern u8  D_801EAF2C[][4];
/* @source 0x801EAF3C @kind unknown — per-rank percent table the rank list scales
 * by; its own symbol so the read folds as `%hi`/`%lo` instead of `lui`+`ori`. */
extern const u16 rankPercentages[];
/* @source 0x801EB550 @kind unknown */
extern Battle03RankEntry rankingEntries[];
/* @source 0x801EAF48 @kind unknown — per-rank random-bonus table the enemy arm
 * adds to the enemy value. */
extern const s8 enemyRankBonuses[];
void drawQuadTemplateColor(s16 arg0, s16 arg1, s32 arg2, s32 arg3);
void drawTableTilePrim(s16 arg0, s16 arg1, s32 arg2, s32 arg3);
void drawColorTilePrim(s16 x, s16 y, u8 tileIndex, s32 packedColor, u8 semiTrans);
void renderBattlerStatusGauge(s16 arg0, s16 arg1, u16 arg2, u16 arg3,
                               u8 arg4);
void emitBattlerStatusAccent(u16 arg0, u16 arg1, u8 arg2);
void drawFlatLinePrim(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5,
                   u8 arg6);
u8   canReuseUiOwner(u32 arg0);

u32  findThresholdRank(u8 arg0, u32 arg1);
u8   isStrictActorCandidate(u32 arg0);
u8   isBattlerActorEligible(u32 arg0);
u8   isBattlerRankingEligible(u32 arg0);
u8   localBattlerMeetsThresholds(u32 arg0, u32 arg1, u32 arg2);
u8   enemyBattlerMeetsThresholds(u32 arg0, s32 arg1, u32 arg2);
void clearRankingScratch(void);
void rebuildPendingGroupQueue(void);
void buildRankingList(void);
u32  resolveDamageNegation(s16 arg0, u32 arg1, u32 arg2);
u32  computeAverageLocalValue(void);
u32  applyDamageVarianceModifiers(u32 arg0, u8 arg1, s32 arg2);
s32  resolveBattlerDamageAmount(u8 attacker, u8 target, u16 kind_mask);
u32  mathBaseDamageAmount(u8 arg0, u8 arg1, s8 arg2);
u32  resolveEnemyTargetDamage(s16 arg0, u8 arg1, u8 arg2);
s16  stateResolvedDamageTarget(u8 attacker, u8 target);
void copyLocalTemplates(void);
void clearBattlerActionFlags(u8 arg0);
void consumePendingGroupQueue(void);
void transformMotionPair(s32 arg0);
void transformPositionPair(s32 arg0);
u8   checkLocalQueuedBranch(void);
void submitCurrentWorkEffect(u32 arg0);
void copyCurrentVisibleTemplate(u32 arg0);
void submitMaskedEffect(u32 arg0);
void copyCurrentBattlerQueued(void);
void stepEffectOscillator(void);
u8   advanceCounterStorePacked(u32 arg0, u32 arg1);
void initModeTuple530(void);
u8   scanTriggerTableSubmit(u16 arg0, u32 arg1);
void advanceRankedLocalCounter(u32 arg0);
void clearPendingBit(u32 arg0);
void copyActiveBattlerRecords(void);
void overwriteEventSlot(u32 arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4, u32 arg5);
void noopHandler(void);
void noopHandler2(void);
void deactivateBattleDispatchSlots(void);
u8   queuedSlotKindAbsent(s8 arg0);
void pushUiRingTriple(s8 arg0, s8 arg1, u32 arg2);
u8   hasUiRingWork(void);
void submitSlotScriptEvent(s32 arg0);
void queueActiveBattlerSnapshots(void);
u8   allLocalRecordsReady(void);
void selectLocalCleanupSubstate(void);
void rebuildLocalBandsField(void);
void stateResetLocalGated(void);
void resetLocalWorkState(void);
u8   enemyReadyOrHelper2(void);
u8   checkEnemyQueuedPredicate(void);
void stateDeriveScriptFlag(u32 arg0);
void setupEnemyCueLoader(void);
void stateResetEnemyGated(void);
void initializeFlippedWorkDecay(void);
void collectRandomEnemyEntries(void);
void submitEffectUnlessUnset(u16 arg0);
void submitAfterCountdown(void);
void decrementThenSubmit(void);
void applyGravityOrReset(void);
void accumulateEnemyTotals(void);
void resetEnemyScratchState(void);
void raiseBit80AllocSlot(void);
void clearQueuedSlotState(void);
void requestFrontSelector(void);
void enterFrontendMode(void);
void resetAllQueuedSlots(void);
void renderRollDigitRun(u8 arg0);
u8   checkWorkStatusPair(void);
void deriveQueuedDrawPosition(void);
u8   selectNextMaskBit(void);
void computePanelRatio(void);
void renderPanelActivateTask(void);
void queueModeDependentEvent(void);
void queueScriptEvent(u32 arg0, u32 arg1);
void renderIconCell(s16 arg0, s16 arg1, s32 arg2, s32 arg3);
void drawFullscreenFadeTile(void);
void drawScratchColorTile(s16 arg0, s16 arg1, s32 arg2);
void drawSpriteAbrHalf(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5,
                   u8 arg6);
void drawSpriteAbrFull(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5,
                   u8 arg6);
void renderSpritePrim8X8(u16 arg0, u16 arg1, u8 arg2, u8 arg3, u8 arg4);
void renderSpriteQuad(s16 arg0, s16 arg1, s32 arg2, s32 arg3);
u8   pickRandomUnblockedId(u8 arg0);
u8   selectEnemyResult(u8 arg0);
u8   pickLowestEnemyId(void);
u8   pickTargetByMode(u8 arg0);
u8   pickLowestLocalSlot(u8 enemyIndex);
u8   enemyReadyOrHelper1(void);
u8   pickTargetOrFf(u8 arg0);
void dispatchFrontScriptTable(void);
void dispatchMotionTable(void);
extern Battle03Handler resultSubstateHandlers[]; /* @source 0x801EB454 @kind unknown */

void dispatchResultSubstateTable(void);
void dispatchActiveSlot(void);
void runQueuedSlotHandlers(void);
void callGroupPhaseHandler(void);
void dispatchPreviewResult(void);
void dispatchPanelState(void);
void stateClampPanelState(void);
void forwardPanelColumns(void);
void callD8450WhenIdle(void);
void activatePanelTask(void);
void commitQueuedPanelTask(void);
void callPanelForwardingTable(u8* arg0, s16* arg1, s16* arg2, s16* arg3, s16* arg4,
                  u8* arg5, s16* arg6, u8* selector);
void dispatchResultAuxState(void);
void func_801E8684(void);
void stateAdvanceTimerMask(void);
void drawPanelStripEvent(void);
void advancePanelHandlerMask(void);
void dispatchPanelTaskState(void);
void drawPanelRingPrim(void);
u8   advanceUiRingCheck(void);
u8   countMessageTokens(u8* arg0);

#define BATTLE_LOCAL_WORK_ARRAY PSX_PTR(volatile Battle03LocalWork, 0x80145e90u)
#define BATTLE_ENEMY_WORK_ARRAY PSX_PTR(volatile Battle03EnemyWork, 0x801eb630u)
#define BATTLE_LOCAL_WORK_PTR                                                  \
  PSX_REF(volatile Battle03LocalWork*, 0x80146250u)
#define BATTLE_GLOBAL_BYTE_62FC(index)                                         \
  PSX_REF(volatile u8, 0x801462fcu + (u32)(index))
#define BATTLE_GLOBAL_BYTE_62F6(index)                                         \
  PSX_REF(volatile u8, 0x801462f6u + (u32)(index))
#define BATTLE_GLOBAL_BYTE_630C(index)                                         \
  PSX_REF(volatile u8, 0x8014630cu + (u32)(index))
#define BATTLE_UI_CHAR_BUFFER PSX_PTR(volatile u8, 0x80145ad4u)
#define BATTLE_GLOBAL_HALF_6334(index)                                         \
  PSX_REF(volatile u16, 0x80146334u + ((u32)(index) * 2u))
#define BATTLE_GLOBAL_BYTE_6354(index)                                         \
  PSX_REF(volatile u8, 0x80146354u + (u32)(index))
#define BATTLE_GLOBAL_PTR_6380 PSX_REF(volatile u8 *, 0x80146380u)
#define BATTLE_LOCAL_SCRATCH_PTR                                               \
  PSX_REF(volatile Battle03LocalWork*, 0x1f800044u)
#define BATTLE_ENEMY_SCRATCH_PTR SPAD_PTR_SLOT(volatile Battle03EnemyWork, 0x44u)
/* @kind: bss (map symbol: battleCurrentEnemyWork) — current Battle03EnemyWork pointer cell. */
#define BATTLE_CURRENT_ENEMY_PTR                                               \
  PSX_REF(volatile Battle03EnemyWork*, 0x801eb4e8u)
#define BATTLE_SLOT_STORE_FLAG(index)                                          \
  PSX_REF(volatile u8, 0x801ec339u + ((u32)(index) * 0x78u))
#define BATTLE_SLOT_STORE_PTR(index)                                           \
  PSX_REF(volatile u32, 0x801ec3a4u + ((u32)(index) * 0x78u))
#define BATTLE_SLOT_STORE_WORD_34(index)                                       \
  PSX_REF(volatile u32, 0x801ec364u + ((u32)(index) * 0x78u))
#define BATTLE_SLOT_STORE_WORD_38(index)                                       \
  PSX_REF(volatile u32, 0x801ec368u + ((u32)(index) * 0x78u))
#define BATTLE_SLOT_STORE_WORD_3C(index)                                       \
  PSX_REF(volatile u32, 0x801ec36cu + ((u32)(index) * 0x78u))
#define BATTLE_EVENT_SLOT_FLAG(index)                                          \
  PSX_REF(volatile u8, 0x801eb4f0u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_A(index)                                             \
  PSX_REF(volatile u8, 0x801eb4f1u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_B(index)                                             \
  PSX_REF(volatile u8, 0x801eb4f2u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_C(index)                                             \
  PSX_REF(volatile u8, 0x801eb4f3u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_KIND(index)                                          \
  PSX_REF(volatile u8, 0x801eb4f5u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_MODE(index)                                          \
  PSX_REF(volatile u8, 0x801eb4f6u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_WORD(index)                                          \
  PSX_REF(volatile u32, 0x801eb4f4u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_HALF(index)                                          \
  PSX_REF(volatile u16, 0x801eb4f8u + ((u32)(index) * 0x0cu))
#define BATTLE_EVENT_SLOT_BYTE(index)                                          \
  PSX_REF(volatile u8, 0x801eb4fau + ((u32)(index) * 0x0cu))
#define BATTLE_SLOT_STORE_BYTE_29(index)                                       \
  PSX_REF(volatile u8, 0x801ec359u + ((u32)(index) * 0x78u))
#define BATTLE_SLOT_STORE_BYTE_5C(index)                                       \
  PSX_REF(volatile u8, 0x801ec38cu + ((u32)(index) * 0x78u))
#define BATTLE_LOCAL_STATE_TABLE                                               \
  PSX_PTR(const volatile Battle03Handler, 0x801eb120u)
#define BATTLE_LOCAL_FLAGS_80(work) PSX_REF(volatile u16, (u32)(work) + 0x80u)
#define BATTLE_LOCAL_BYTE_79(work)  PSX_REF(volatile u8, (u32)(work) + 0x79u)
#define BATTLE_LOCAL_BYTE_82(work)  PSX_REF(volatile u8, (u32)(work) + 0x82u)
#define BATTLE_LOCAL_BYTE_85(work)  PSX_REF(volatile u8, (u32)(work) + 0x85u)
#define BATTLE_LOCAL_BYTE_86(work)  PSX_REF(volatile u8, (u32)(work) + 0x86u)
#define BATTLE_LOCAL_BYTE_87(work)  PSX_REF(volatile u8, (u32)(work) + 0x87u)
#define BATTLE_LOCAL_BYTE_4B(work)  PSX_REF(volatile u8, (u32)(work) + 0x4bu)
#define BATTLE_LOCAL_BYTE_09(work)  PSX_REF(volatile u8, (u32)(work) + 9u)
#define BATTLE_LOCAL_BYTE_0A(work)  PSX_REF(volatile u8, (u32)(work) + 10u)
#define BATTLE_LOCAL_BYTE_119(work) PSX_REF(volatile u8, (u32)(work) + 0x119u)
#define BATTLE_LOCAL_BYTE_118(work) PSX_REF(volatile u8, (u32)(work) + 0x118u)
#define BATTLE_LOCAL_HALF_11A(work) PSX_REF(volatile u16, (u32)(work) + 0x11au)
#define BATTLE_LOCAL_WORD_124(work) PSX_REF(volatile u32, (u32)(work) + 0x124u)
#define BATTLE_LOCAL_WORD_128(work) PSX_REF(volatile u32, (u32)(work) + 0x128u)
#define BATTLE_ABILITY_RECORD_TABLE ABILITY_OBJECTS
#define BATTLE_LOCAL_KIND_MASK(kind)                                           \
  (BATTLE_ABILITY_RECORD_TABLE[(kind)].tail_10.selection_mask)
#define BATTLE_PANEL_SLOT_MASK(kind)                                           \
  PSX_REF(volatile u8, 0x801d90ebu + ((u32)(kind) * 0x18u))
#define BATTLE_LOCAL_HALF_8A(work)  PSX_REF(volatile u16, (u32)(work) + 0x8au)
#define BATTLE_LOCAL_HALF_90(work)  PSX_REF(volatile u16, (u32)(work) + 0x90u)
#define BATTLE_LOCAL_HALF_92(work)  PSX_REF(volatile u16, (u32)(work) + 0x92u)
#define BATTLE_LOCAL_HALF_96(work)  PSX_REF(volatile u16, (u32)(work) + 0x96u)
#define BATTLE_LOCAL_HALF_98(work)  PSX_REF(volatile u16, (u32)(work) + 0x98u)
#define BATTLE_LOCAL_BYTE_8C(work)  PSX_REF(volatile u8, (u32)(work) + 0x8cu)
#define BATTLE_LOCAL_BYTE_9E(work)  PSX_REF(volatile u8, (u32)(work) + 0x9eu)
#define BATTLE_LOCAL_BYTE_A6(work)  PSX_REF(volatile u8, (u32)(work) + 0xa6u)
#define BATTLE_LOCAL_BYTE_A9(work)  PSX_REF(volatile u8, (u32)(work) + 0xa9u)
#define BATTLE_LOCAL_HALF_1E(work)  PSX_REF(volatile u16, (u32)(work) + 0x1eu)
#define BATTLE_LOCAL_BYTE_136(work) PSX_REF(volatile u8, (u32)(work) + 0x136u)
#define BATTLE_LOCAL_BYTE_137(work) PSX_REF(volatile u8, (u32)(work) + 0x137u)
#define BATTLE_LOCAL_BYTE_138(work) PSX_REF(volatile u8, (u32)(work) + 0x138u)
#define BATTLE_LOCAL_BYTE_139(work) PSX_REF(volatile u8, (u32)(work) + 0x139u)
#define BATTLE_LOCAL_WORD_134(work) PSX_REF(volatile u32, (u32)(work) + 0x134u)
#define BATTLE_LOCAL_BYTE_134(work) PSX_REF(volatile u8, (u32)(work) + 0x134u)
#define BATTLE_LOCAL_BYTE_120(work) PSX_REF(volatile u8, (u32)(work) + 0x120u)
#define BATTLE_LOCAL_BYTE_121(work) PSX_REF(volatile u8, (u32)(work) + 0x121u)
#define BATTLE_LOCAL_BYTE_13C(work) PSX_REF(volatile u8, (u32)(work) + 0x13cu)
#define BATTLE_LOCAL_HALF_2C(work)  PSX_REF(volatile u16, (u32)(work) + 0x2cu)
#define BATTLE_LOCAL_STATE_TABLE_015C                                          \
  PSX_PTR(const volatile Battle03Handler, 0x801eb15cu)
#define BATTLE_LOCAL_STATE_TABLE_0188                                          \
  PSX_PTR(const volatile Battle03Handler, 0x801eb188u)
#define BATTLE_LOCAL_BYTE_TABLE_018C PSX_PTR(const volatile u8, 0x801eb18cu)
#define BATTLE_LOCAL_BYTE_TABLE_0198 PSX_PTR(const volatile u8, 0x801eb198u)
#define BATTLE_LOCAL_SUBSTATE3_TABLE                                           \
  PSX_PTR(const volatile Battle03Handler, 0x801eb1e0u)
#define BATTLE_LOCAL_STATE4_TABLE                                              \
  PSX_PTR(const volatile Battle03Handler, 0x801eb210u)
#define BATTLE_LOCAL_ALT_STATE3_TABLE                                          \
  PSX_PTR(const volatile Battle03Handler, 0x801eb218u)
#define BATTLE_LOCAL_STATE2_CLASS_TABLE                                        \
  PSX_PTR(const volatile Battle03Handler, 0x801eb224u)
#define BATTLE_LOCAL_STATE2_EVENT_TABLE                                        \
  PSX_PTR(const volatile Battle03Handler, 0x801eb26cu)
#define BATTLE_LOCAL_STATE2_FOLLOWUP_TABLE                                     \
  PSX_PTR(const volatile Battle03Handler, 0x801eb274u)
#define BATTLE_LOCAL_DEFAULT_CLASS_TABLE                                       \
  PSX_PTR(const volatile Battle03Handler, 0x801eb27cu)
#define BATTLE_ENEMY_FLAGS_82(work) PSX_REF(volatile u16, (u32)(work) + 0x82u)
#define BATTLE_ENEMY_FLAGS_80(work) PSX_REF(volatile u16, (u32)(work) + 0x80u)
#define BATTLE_ENEMY_BYTE_7E(work)  PSX_REF(volatile u8, (u32)(work) + 0x7eu)
#define BATTLE_ENEMY_BYTE_7D(work)  PSX_REF(volatile u8, (u32)(work) + 0x7du)
#define BATTLE_ENEMY_BYTE_7C(work)  PSX_REF(volatile u8, (u32)(work) + 0x7cu)
#define BATTLE_ENEMY_BYTE_7F(work)  PSX_REF(volatile u8, (u32)(work) + 0x7fu)
#define BATTLE_ENEMY_BYTE_02(work)  PSX_REF(volatile u8, (u32)(work) + 2u)
#define BATTLE_ENEMY_BYTE_03(work)  PSX_REF(volatile u8, (u32)(work) + 3u)
#define BATTLE_ENEMY_BYTE_04(work)  PSX_REF(volatile u8, (u32)(work) + 4u)
#define BATTLE_ENEMY_BYTE_05(work)  PSX_REF(volatile u8, (u32)(work) + 5u)
#define BATTLE_ENEMY_HALF_AA(work)  PSX_REF(volatile u16, (u32)(work) + 0xaau)
#define BATTLE_ENEMY_HALF_84(work)  PSX_REF(volatile u16, (u32)(work) + 0x84u)
#define BATTLE_ENEMY_BYTE_88(work)  PSX_REF(volatile u8, (u32)(work) + 0x88u)
#define BATTLE_ENEMY_HALF_A8(work)  PSX_REF(volatile u16, (u32)(work) + 0xa8u)
#define BATTLE_ENEMY_HALF_FA(work)  PSX_REF(volatile u16, (u32)(work) + 0xfau)
#define BATTLE_ENEMY_BYTE_F5(work)  PSX_REF(volatile u8, (u32)(work) + 0xf5u)
#define BATTLE_ENEMY_BYTE_FC(work)  PSX_REF(volatile u8, (u32)(work) + 0xfcu)
#define BATTLE_ENEMY_BYTE_FD(work)  PSX_REF(volatile u8, (u32)(work) + 0xfdu)
#define BATTLE_ENEMY_HALF_F6(work)  PSX_REF(volatile u16, (u32)(work) + 0xf6u)
#define BATTLE_ENEMY_WORD_100(work) PSX_REF(volatile u32, (u32)(work) + 0x100u)
#define BATTLE_ENEMY_BYTE_100(work) PSX_REF(volatile u8, (u32)(work) + 0x100u)
#define BATTLE_ENEMY_WORD_104(work) PSX_REF(volatile u32, (u32)(work) + 0x104u)
#define BATTLE_ENEMY_BYTE_112(work) PSX_REF(volatile u8, (u32)(work) + 0x112u)
#define BATTLE_ENEMY_BYTE_114(work) PSX_REF(volatile u8, (u32)(work) + 0x114u)
#define BATTLE_ENEMY_BYTE_115(work) PSX_REF(volatile u8, (u32)(work) + 0x115u)
#define BATTLE_ENEMY_BYTE_E0(work)  PSX_REF(volatile u8, (u32)(work) + 0xe0u)
#define BATTLE_ENEMY_BYTE_E6(work)  PSX_REF(volatile u8, (u32)(work) + 0xe6u)
#define BATTLE_WEIGHT_TABLE_0394       PSX_PTR(const volatile u8, 0x801eb394u)
#define BATTLE_WEIGHT_TABLE_039C       PSX_PTR(const volatile u8, 0x801eb39cu)
#define BATTLE_RANDOM_TABLE_AC58       PSX_PTR(const volatile u8, 0x801eac58u)
#define BATTLE_RANDOM_TABLE_AC78       PSX_PTR(const volatile u8, 0x801eac78u)
/* @kind: rodata (map symbol: battleCommandEntryTable) — command entries: 12-byte params + 16-byte name. */
#define BATTLE_RANK_TABLE_AF88         PSX_PTR(const volatile u8, 0x801eaf88u)
#define BATTLE_VARIANCE_TABLE_AFA0     PSX_PTR(const volatile s32, 0x801eafa0u)
#define BATTLE_SCALE_TABLE_AFC0        PSX_PTR(const volatile s16, 0x801eafc0u)
#define BATTLE_DAMAGE_SCALE_TABLE_0C7C PSX_PTR(const volatile u8, 0x801d0c7cu)
#define BATTLE_EVENT_PICK_TABLE_0C98   PSX_PTR(const volatile u8, 0x801d0c98u)
#define BATTLE_EVENT_PICK_TABLE_0CB8   PSX_PTR(const volatile u8, 0x801d0cb8u)
#define BATTLE_VARIANCE_TABLE_AF94     PSX_PTR(const volatile u8, 0x801eaf94u)
#define BATTLE_TARGET_MODE_PACK(index)                                         \
  PSX_REF(volatile u8, 0x800b51f8u + (u32)(index))
#define BATTLE_KIND_BYTE_00(kind)                                              \
  PSX_REF(volatile u8, 0x801ca718u + ((u32)(kind) * 0x14u))
#define BATTLE_LOCAL_PRESENTATION_BYTE3_TABLE                                  \
  PSX_PTR(const volatile Battle03Handler, 0x801eb430u)
#define BATTLE_QUEUED_RESULT_SUBSTATE_TABLE                                    \
  PSX_PTR(const volatile Battle03Handler, 0x801eb454u)
#define BATTLE_ACTIVE_SLOT_TABLE_0                                             \
  PSX_PTR(const volatile Battle03Handler, 0x801d0cd0u)
#define BATTLE_QUEUED_SLOT_TABLE                                               \
  PSX_PTR(const volatile Battle03Handler, 0x801d0cc0u)
#define BATTLE_PANEL_TASK_ROOT_TABLE                                           \
  PSX_PTR(const volatile Battle03Handler, 0x801d0f80u)
#define BATTLE_PANEL_TASK_PTR SPAD_PTR_SLOT(volatile u8, 0x80148648u)
#define BATTLE_PANEL_TASK_HALF_04                                              \
  PSX_REF(volatile u16, (u32)(BATTLE_PANEL_TASK_PTR) + 4)
#define BATTLE_PANEL_TASK_HALF_06                                              \
  PSX_REF(volatile u16, (u32)(BATTLE_PANEL_TASK_PTR) + 6)
#define BATTLE_PANEL_TASK_BYTE_03                                              \
  PSX_REF(volatile u8, (u32)(BATTLE_PANEL_TASK_PTR) + 3)
#define BATTLE_PANEL_TASK_BYTE_0F                                              \
  PSX_REF(volatile u8, (u32)(BATTLE_PANEL_TASK_PTR) + 0xf)
#define BATTLE_PANEL_TASK_BYTE_0A                                              \
  PSX_REF(volatile u8, (u32)(BATTLE_PANEL_TASK_PTR) + 0x0au)
#define BATTLE_PANEL_TASK_BYTE_0B                                              \
  PSX_REF(volatile u8, (u32)(BATTLE_PANEL_TASK_PTR) + 0x0bu)
#define BATTLE_PANEL_TASK_BYTE_0D                                              \
  PSX_REF(volatile u8, (u32)(BATTLE_PANEL_TASK_PTR) + 0x0du)
#define BATTLE_PANEL_TASK_HALF_10                                              \
  PSX_REF(volatile u16, (u32)(BATTLE_PANEL_TASK_PTR) + 0x10)
#define BATTLE_PANEL_TASK_HALF_12                                              \
  PSX_REF(volatile u16, (u32)(BATTLE_PANEL_TASK_PTR) + 0x12)
#define BATTLE_UI_RING_BYTE0(index)                                            \
  PSX_REF(volatile u8, 0x801eb5b0u + ((u32)(index) * 8u))
#define BATTLE_UI_RING_BYTE1(index)                                            \
  PSX_REF(volatile u8, 0x801eb5b1u + ((u32)(index) * 8u))
#define BATTLE_UI_RING_WORD2(index)                                            \
  PSX_REF(volatile u32, 0x801eb5b4u + ((u32)(index) * 8u))
#define BATTLE_UI_RING_BYTE(index)                                             \
  PSX_REF(volatile u8, 0x801eb4fau + ((u32)(index) * 0x0cu))
#define BATTLE_UI_RING_WORD(index)                                             \
  PSX_REF(volatile u32, 0x801eb4f4u + ((u32)(index) * 0x0cu))
#define BATTLE_UI_MODE_TABLE_AF27       PSX_PTR(const volatile u8, 0x801eaf27u)
#define BATTLE_QUAD_OFFSET_TABLE_AD30   PSX_PTR(const volatile s16, 0x801ead30u)
#define BATTLE_SPRITE_OFFSET_TABLE_AE50 PSX_PTR(const volatile s16, 0x801eae50u)
#define BATTLE_ICON_OFFSET_TABLE_AE94   PSX_PTR(const volatile u8, 0x801eae94u)
#define BATTLE_PANEL_FRAME_TABLE_AEE8   PSX_PTR(const volatile s16, 0x801eaee8u)
#define BATTLE_PANEL_ICON_TABLE_AEB0    PSX_PTR(const volatile u32, 0x801eaeb0u)
#define BATTLE_ICON_CLUT_TABLE_0C64     PSX_PTR(const volatile u8, 0x801d0c64u)
#define BATTLE_GLOBAL_PTR_BF08          SPAD_PTR_SLOT(volatile u8, 0x801ebf08u)
#define BATTLE_PANEL_TASK_ICON_TABLE                                           \
  PSX_PTR(const volatile Battle03Handler, 0x801d0ff8u)
#define BATTLE_RESULT_UI_AUX_HANDLER_0 ((Battle03Handler)0x801e8684u)
#define BATTLE_RESULT_UI_AUX_HANDLER_1 ((Battle03Handler)0x801e8d04u)
#define BATTLE_PREVIEW_SEQUENCE_TABLE                                          \
  PSX_PTR(const volatile Battle03Handler, 0x801d0f44u)

/* Scratchpad flags at 0x1F800000 (u16). */
#define BATTLE_SCRATCH_FLAGS SPAD_REF(volatile u16, 0u)

/* Scratchpad pointer cell at 0x1F800044, read as several cell types. */
#define BATTLE_SCRATCH_CELL_U8PTR PSX_REF(volatile u8*, 0x1f800044u)

/* Local-work-array (0x80145e90, stride 0x140) absolute-field accessors. */
#define BATTLE_LOCAL_ABS_HALF_5F10(index)                                      \
  PSX_REF(volatile u16, 0x80145f10u + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_HALF_5F18(index)                                      \
  PSX_REF(volatile u16, 0x80145f18u + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_HALF_5F1A(index)                                      \
  PSX_REF(volatile u16, 0x80145f1au + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_BYTE_5F1C(index)                                      \
  PSX_REF(volatile u8, 0x80145f1cu + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_BYTE_5FB0(index)                                      \
  PSX_REF(volatile u8, 0x80145fb0u + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_HALF_5F28(index)                                      \
  PSX_REF(volatile u16, 0x80145f28u + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_BYTE_5FCC(index)                                      \
  PSX_REF(volatile u8, 0x80145fccu + ((u32)(index) * 0x140u))
#define BATTLE_LOCAL_ABS_WORD_5F04(index)                                      \
  PSX_PTR(volatile u32, 0x80145f04u + ((u32)(index) * 0x140u))

/* Ability template records (0x80144968, stride 0xa4) absolute-field accessors. */
#define BATTLE_TEMPLATE_ABS_WORD_4968(index)                                   \
  PSX_PTR(const volatile u32, 0x80144968u + ((u32)(index) * 0xa4u))
#define BATTLE_TEMPLATE_ABS_HALF_497C(index)                                   \
  PSX_REF(volatile u16, 0x8014497cu + ((u32)(index) * 0xa4u))
#define BATTLE_TEMPLATE_ABS_HALF_497E(index)                                   \
  PSX_REF(volatile u16, 0x8014497eu + ((u32)(index) * 0xa4u))
#define BATTLE_TEMPLATE_ABS_HALF_4974(index)                                   \
  PSX_REF(volatile u16, 0x80144974u + ((u32)(index) * 0xa4u))
#define BATTLE_TEMPLATE_ABS_BYTE_4980(index)                                   \
  PSX_REF(volatile u8, 0x80144980u + ((u32)(index) * 0xa4u))

/* Enemy-work-array (0x801eb630, stride 0x118) absolute-field accessors. */
#define BATTLE_ENEMY_ABS_HALF_6B2(index)                                       \
  PSX_REF(volatile u16, 0x801eb6b2u + ((u32)(index) * 0x118u))


/* UI ring head byte at 0x801ec328. */
#define BATTLE_UI_RING_HEAD PSX_REF(volatile u8, 0x801ec328u)

/* Local-state dispatch tables reached as (0x801f0000 - offset) + index*4. */
#define BATTLE_DISPATCH_STATE2_CLASS(index)                                    \
  PSX_PTR(const volatile Battle03Handler, 0x801eb124u + ((u32)(index) * 4u))
#define BATTLE_DISPATCH_STATE2_EVENT(index)                                    \
  PSX_PTR(const volatile Battle03Handler, 0x801eb16cu + ((u32)(index) * 4u))
#define BATTLE_DISPATCH_STATE2_FOLLOWUP(index)                                 \
  PSX_PTR(const volatile Battle03Handler, 0x801eb174u + ((u32)(index) * 4u))
#define BATTLE_DISPATCH_PRESENTATION_BYTE3(index)                              \
  PSX_PTR(const volatile Battle03Handler, 0x801eb24cu + ((u32)(index) * 4u))
#define BATTLE_DISPATCH_QUEUED_RESULT(index)                                   \
  PSX_PTR(const volatile Battle03Handler, 0x801eb270u + ((u32)(index) * 4u))

/* Offset/position tables for queued-slot rendering (deriveQueuedDrawPosition). */
/* +0x03 byte of each 0x88-byte class record; non-volatile so GCC keeps the
 * constant as the load displacement (`lui $at; addu $at,idx,$at; lbu %lo`). */
#define BATTLE_CLASS_BYTE_0C0CE(b)                                             \
  PSX_REF(u8, 0x800e40ceu + ((u32)(b) * 0x88u))

/* Panel-task root pointer cell at 0x801485c8 (u8* volatile). */
#define BATTLE_PANEL_ROOT_CELL PSX_REF(u8* volatile, 0x801485c8u)
#define BATTLE_PANEL_ROOT_BASE PSX_PTR(u8* volatile, 0x80150000u)

/* Base-pointer accessors for fixed RAM regions (preserve lui+offset codegen). */
#define BATTLE_GLOBAL_RAM_U8  PSX_PTR(volatile u8, 0x80140000u)
#define BATTLE_GLOBAL_RAM_U16 PSX_PTR(volatile u16, 0x80140000u)
#define BATTLE_GLOBAL_RAM_U32 PSX_PTR(volatile u32, 0x80140000u)
#define BATTLE_HIGH_RAM_U8    PSX_PTR(volatile u8, 0x801f0000u)
#define BATTLE_HIGH_RAM_U16   PSX_PTR(volatile u16, 0x801f0000u)
#define BATTLE_HIGH_RAM_U32   PSX_PTR(volatile u32, 0x801f0000u)

/* Additional fixed-base tables and dispatch helpers. */
#define BATTLE_ENEMY_TABLE_6D8    PSX_PTR(volatile u16, 0x801eb6d8u)
#define BATTLE_MODE_TUPLE_62E0    PSX_PTR(volatile u8, 0x801462e0u)
#define BATTLE_TABLE_81B10        PSX_PTR(volatile u8, 0x80181b10u)
#define BATTLE_SCRIPT_TABLE_490D8 PSX_PTR(void, 0x801490d8u)
#define BATTLE_ROM_BASE_D0000     PSX_PTR(const u8, 0x801d0000u)
#define BATTLE_DISPATCH_SUBSTATE3(index)                                       \
  PSX_PTR(const volatile Battle03Handler, 0x801eb1e0u + ((u32)(index) * 4u))

/* Single fixed-address globals (inline; no symbol binding required). */
#define BATTLE_GLOBAL_WORD_598C  PSX_REF(u32, 0x8014598cu)
#define BATTLE_GLOBAL_BYTE_62F3  PSX_REF(u8, 0x801462f3u)

/* @source 0x801EAFF4 @kind unknown — 12-byte command parameter rows; byte +0
 * is the retry rate index and byte +8 the trigger rate read by
 * shouldTriggerBattlerCountdown. */
extern u8 battleCommandEntryTable[];

/* @source 0x801EB4E8 @kind unknown */
extern Battle03EnemyWork* battleCurrentEnemyWork;

#endif
