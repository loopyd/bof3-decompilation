#ifndef EMI_SISYOU_00_INTERNAL_H
#define EMI_SISYOU_00_INTERNAL_H

#include "bof3/context.h"
#include "gpu/prim.h"

/* One 8-byte entry of the shared 0x801CB8DC value table; only the leading u16
 * is consumed by this overlay. */
typedef struct SisyouValueRecord {
  u16 value;
  u8 unk_02[6];
} SisyouValueRecord;

/* Word/halfword views of the 0x0C status halfword pair of the 164-byte records
 * at 0x80144968: the badge test reads the whole word, the marker and limit
 * tests read single status bits through the halfword view. */
typedef union SisyouEntryStatus {
  u32 word;
  u16 half;
} SisyouEntryStatus;

/* One 164-byte entry of the 0x80144968 record table; only the fields consumed
 * by renderMasterListRow are named. */
typedef struct SisyouEntry {
  u8 unk_00[5];
  u8 unk_05;                /* icon kind selected by emitPanelKindSprite */
  u8 unk_06;                /* value byte and renderEntryValueLine argument */
  u8 unk_07;
  u32 unk_08;               /* renderEntryValueLine numeric row base */
  SisyouEntryStatus status; /* +0x0C */
  u16 unk_10;
  u16 unk_12;
  u16 unk_14;               /* first limit, compared against 2 */
  u16 unk_16;               /* second value, compared against 0 */
  u8 unk_18[3];
  u8 unk_1B;                /* badge byte compared against 0xFF by renderMasterSummaryPanel */
  u16 unk_1C;               /* first value formatted after the first limit */
  u16 unk_1E;               /* second limit, shifted right by 2 */
  u16 unk_20;               /* Pwr value row formatted by renderMasterSummaryPanel */
  u16 unk_22;               /* Def value row formatted by renderMasterSummaryPanel */
  u16 unk_24;               /* Agl value row formatted by renderMasterSummaryPanel */
  u16 unk_26;               /* Int value row formatted by renderMasterSummaryPanel */
  u8 unk_28[0x7C];          /* record tail, stride is 0xA4 */
} SisyouEntry;

/* @source 0x8014598C @kind unknown */
/* Shared primitive cursor (PsyQ SDK, owned by the main exe). */
extern u8* g_PrimCursor;

/* Main-RAM globals owned by the loaded image. */
/* @source 0x80010000 @kind table */
/* Offset table over the 0x80010000 main-RAM base: updateEntryActionPanel adds the entry
 * selected by its argument to that base to obtain the texture handle passed to
 * drawEncodedTextAt. */
extern u16 encodedTextOffsetTable[];
/* @source 0x80144952 @kind unknown */
/* Byte read as the emitted panel strip's fifth argument. */
extern u8 clutBank;
/* @source 0x80145AA8 @kind unknown */
/* Shared pad-state word; updateEntryActionPanel reads it through the array form so its
 * address stays materialized in a register across the decodePadDirection call. */
extern u16 GAME_FRONT_PAD_STATE[];
/* @source 0x80145AC2 @kind unknown */
/* Shared pressed-button mask matched against GAME_FRONT_PAD_STATE by updateEntryActionPanel. */
extern u16 confirmPadMaskState;
/* @source 0x80145AC4 @kind unknown */
/* Shared pressed-button mask matched against GAME_FRONT_PAD_STATE by updateEntryActionPanel. */
extern u16 padCancelMaskState;
/* @source 0x80145FCC @kind table */
/* First byte of each D_80146254-entry, 0x140-byte-stride record drawn by
 * advancePanelSlideIndex. */
extern u8 characterIndexTable[];
/* @source 0x80144968 @kind unknown */
extern u8 characterRecordTable[];
/* @source 0x80144983 @kind table */
/* Owner byte of each 164-byte record at 0x80144968 (record offset +0x1B);
 * compared against masterIndex when scanning the visible records. */
extern u8 masterRecordOwnerTable[];
/* @source 0x80144F59 @kind unknown */
/* Confirmation bits 3..5 of the master states 0xB, 0xD and 0xE set by
 * confirmSelectedEntry once their record's +6/+0x84 byte difference reaches three. */
extern u8 D_80144F59;
/* @source 0x80145024 @kind unknown */
/* Stream index hint byte; its low seven bits select the alternate icon-kind
 * mapping used by emitPanelKindSprite when the requested kind is 4. */
extern u8 D_80145024;
/* @source 0x801490D8 @kind unknown */
extern u8 itemNameStrings[];
/* @source 0x801490F8 @kind unknown */
/* Twelve-byte name work buffer filled from the gate-selected abilityRecordTable ability
 * record by confirmSelectedEntry; byte +0xC terminates it. */
extern u8 sharedTextStrings[];
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x80143E6C @kind unknown */
/* Shared frame counter owned by the main exe; its low bits select the
 * highlight colour group used by the selected-record border. */
extern s32 D_80143E6C;
/* @source 0x801448EC @kind unknown */
extern u8 fairyProgress;
/* @source 0x80146867 @kind unknown */
extern u8 D_80146867;
/* @source 0x80146889 @kind unknown */
extern u8 slotPanelFlagTable[];
/* @source 0x80146254 @kind unknown */
extern u8 D_80146254;
/* @source 0x8014554C @kind unknown */
/* Base address passed with masterIndex to the EXE-side flag helper
 * setSharedFlagBit by startMasterBaseAction. */
extern u8 masterBaseFlagTable;
/* @source 0x8014554F @kind unknown */
/* Base address passed with masterIndex to the EXE-side flag helper
 * setSharedFlagBit. */
extern u8 masterEntryFlagTable;
/* @source 0x801448ED @kind bss */
/* Index of the active master; selects the entry whose action base is read
 * from masterActionBaseTable. */
extern u8 masterIndex;
/* @source 0x801CB8DC @kind table */
/* Shared per-row value table; 99 records per row (0x318-byte row stride,
 * 8-byte record stride). Row summaries are read by sumValueRowPrefix. */
extern SisyouValueRecord characterLevelGrowthTable[][99];
/* @source 0x801CA70C @kind table */
/* Shared ability records; each 0x14-byte record holds the twelve name bytes
 * copied into sharedTextStrings by confirmSelectedEntry. */
extern u8 abilityRecordTable[];
/* @source 0x80145AD4 @kind unknown */
/* Shared sprintf work buffer holding the formatted text row emitted by
 * drawGlyphString. */
extern u8 D_80145AD4[];

/* EMI-local data. */
/* @source 0x801D0C04 @kind rodata */
/* sprintf format strings of the numeric rows: "%3d", "%3d/   " and
 * "   /%3d". */
extern const char statDecimalFormat[];
extern const char stepCounterFormatStrings[];
extern const char masterListLimitFormat[]; /* @source 0x801D0C10 @kind rodata */
/* @source 0x801D3F58 @kind unknown */
/* Byte stream submitted as the sprite record table of drawSpriteRecordTable. */
extern const u8 masterRowPanelTable[];
/* @source 0x801D3FE8 @kind unknown */
/* Sprite record stream submitted to drawSpriteRecordTable by renderMasterSummaryPanel as the
 * panel's filled row. */
extern const u8 summaryPanelFillTable[];
/* @source 0x801D4014 @kind unknown */
/* Sixteen-cell sprite record stream drawn once per panel cell by
 * renderMasterSummaryPanel through drawSpriteRecordTable. */
extern const u8 summaryCellSpriteTable[];
/* @source 0x801D4020 @kind unknown */
/* Panel background sprite record stream submitted to drawSpriteRecordTable by
 * renderMasterSummaryPanel. */
extern const u8 summaryPanelBackgroundTable[];
/* @source 0x801D4038 @kind rodata */
/* Row-label strings "Pwr", "Def", "Int" and "Agl" passed to drawEncodedTextAt
 * as the row texture handle by renderMasterSummaryPanel. */
extern const u8 powerLabel[];
extern const u8 defenseLabel[]; /* @source 0x801D403C @kind rodata */
extern const u8 intelligenceLabel[]; /* @source 0x801D4040 @kind rodata */
extern const u8 agilityLabel[]; /* @source 0x801D4044 @kind rodata */
/* @source 0x801D4048 @kind rodata */
/* Highlight-marker strings "Pois" and "Conf" emitted through
 * drawStyledTextRun. */
extern const u8 poisonLabel[];
extern const u8 confusionLabel[]; /* @source 0x801D4050 @kind rodata */
/* @source 0x801D4058 @kind table */
/* Four-byte icon texture records (u, v and the CLUT VRAM coordinates) indexed
 * by the icon kind selected in emitPanelKindSprite. */
extern u8 iconKindTextureTable[];
/* @source 0x801D4088 @kind table */
/* Per-master gate descriptors of confirmSelectedEntry: twelve bytes per master, six
 * (limit, gate bit) pairs; a limit of 99 with gate bit 0xFF disables a pair. */
extern u8 masterGateLimitTable[];
/* @source 0x801D4089 @kind table */
/* Second byte of each masterGateLimitTable pair: the gate bit tested in the
 * masterIndex + 0x693 bit table. */
extern u8 masterGateBitTable[];
/* @source 0x801D4154 @kind unknown */
/* Six per-master bytes copied into the selected record's offsets 0x85..0x8A
 * by claimSelectedEntry. */
extern u8 masterClaimFieldTable[];
/* @source 0x801D41BC @kind table */
/* Per-master u16 action-id base; adding 4 or 0x11 yields the action id
 * dispatched for the selected master. */
extern u16 masterActionBaseTable[];
/* @source 0x801D4270 @kind table */
extern u8 masterSlotValueTable[];
/* @source 0x801D4284 @kind unknown */
/* Nonzero byte; selects the alternate entry path that starts the selected
 * master's +4 action instead of the record copy path. */
extern u8 alternateEntryState;
/* @source 0x801D41E0 @kind table */
/* Per-mode handler table; indexed by modeIndex and tail-called. */
extern void (*modeDispatchTable[])(void);
/* @source 0x801D41FC @kind table */
/* Handler table indexed by handlerIndexState and tail-called. */
extern void (*masterBaseStepTable[])(void);
/* @source 0x801D4204 @kind table */
/* Handler table indexed by handlerIndexState and tail-called. */
extern void (*entryActionRunTable[])(void);
/* @source 0x801D4240 @kind table */
/* Handler table indexed by handlerIndexState and called (not tail-called). */
extern void (*entryReleaseStepTable[])(void);
/* @source 0x801D4264 @kind table */
/* Handler table indexed by handlerIndexState and called (not tail-called). */
extern void (*entryConfirmStepTable[])(void);
/* @source 0x801D421C @kind table */
/* Handler table indexed by handlerIndexState and tail-called. */
extern void (*entryClaimRunTable[])(void);
/* @source 0x801D4285 @kind bss */
/* Current mode index; selects the handler from the modeDispatchTable table and is
 * set to 6 after an entry action starts. */
extern u8 modeIndex;
/* @source 0x801D4286 @kind unknown */
/* Index selecting the handler from the masterBaseStepTable table. */
extern u8 handlerIndexState;
/* @source 0x801D4287 @kind unknown */
/* Second byte of the three-byte gap between the handler index and the phase
 * byte, cleared by resetModeState. */
extern u8 handlerGapLowState;
/* @source 0x801D4288 @kind unknown */
/* Third byte of the three-byte gap between the handler index and the phase
 * byte, cleared by resetModeState. */
extern u8 handlerGapHighState;
/* @source 0x801D4289 @kind bss */
/* Phase byte written as 4 by queueRestartPanelSlide. */
extern u8 panelSlidePhaseState;
/* @source 0x801D428A @kind unknown */
extern u8 entryCursorStepState;

/* PsyQ SDK primitive setup helpers called by this target.
 * SetSprt8 / SetSemiTrans are declared by <libgpu.h> (via bof3/psyq.h);
 * appendRenderPrim is a game primitive-append helper (lifted in exe/slus_004_22). */
void appendRenderPrim(u32 ot_index, u32 primitive_size);

/* Main-exe functions called by this overlay. */
/* @behavior draws the shaded panel rectangle of one master-list entry: a
 * rect of the given width and height at the masked 16-bit coordinates, the
 * fifth argument being a value read from a byte global at every callsite and
 * the sixth the entry and icon bytes stored into the caller frame.
 * Body not lifted in this target.
 * @source 0x801AE3F0
 */
void drawFramedTexturedPanel(u16 arg0, u16 arg1, u32 arg2, u32 arg3, u32 arg4,
                   u32 arg5);
/* @behavior queues the inner fill rectangle bounded by the two submitted
 * corner coordinates; renderPanelStrip passes the panel's inner top-left corner
 * and the width and height reduced by the four-pixel strip border as its four
 * 16-bit arguments, and 0 as its fifth argument.
 * Body not lifted in this target.
 * @source 0x801AEBA0
 */
void fillFlatRectangle(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 arg4);
/* @behavior draws the submitted text at the given signed coordinates with the
 * justification argument and the string passed as the last argument; the
 * body is not lifted in this target.
 * @source 0x8014FC90
 */
void drawStyledTextRun(s16 arg0, s16 arg1, s32 arg2, u32 arg3, const u8* arg4);
/* @behavior The SLUS routine at this address draws an 8x8 sprite for each
 * non-space glyph and starts a new line on a newline character.
 * @source 0x80150098
 */
void drawGlyphString(s16 arg0, s16 arg1, u32 arg2, const u8* arg3);
/* @behavior submits the byte stream of its third argument; lifted as
 * drawSpriteRecordTable (0x801AF390) in emi/etc/game/00.
 * @source 0x801AF390
 */
void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);
/* @behavior EXE-side helper; updateEntryActionPanel passes the shared pad word masked
 * with 0xA000 and tests the low halfword of the result to decide whether to
 * toggle alternateEntryState. Body not lifted in this target.
 * @source 0x8014E640
 */
s32 decodePadDirection(u32 arg0);
/* @behavior panel coordinate helper called with the computed x (arg0), y
 * (arg1) and a third flag argument that every callsite in the repository
 * passes as 0.
 * @source 0x801647C4
 */
void drawCursorMarker(u16 arg0, u16 arg1, s32 arg2);
void startFrontendAction(s32 arg0);
/* @behavior returns the texture handle for the given colour index; body not
 * lifted in this target.
 * @source 0x801502D0
 */
u32 resolveTextHandle(u32 arg0);
/* @behavior EXE-side icon-record helper called with a zero first argument and
 * the fixed second argument 8 by renderMasterSummaryPanel; body not lifted in this
 * target.
 * @source 0x8016620C
 */
void func_8016620C(u32 arg0, u32 arg1, u32 arg2);
/* Byte-flag helper; arg0 carries the address of the byte flag, arg1 the index
 * reported as its second argument (the same helper family as setSharedFlagBit). */
s32 testSharedFlagBit(u32 arg0, s32 arg1);
void setSharedFlagBit(void* arg0, u8 bit_index);
/* @behavior reports whether the ability record identified by the two byte
 * arguments passes its availability gate; the byte return is tested by
 * confirmSelectedEntry.
 * @source 0x801651DC
 */
u8 checkAbilityGrant(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* @behavior runs the three-argument-id ability gate used by confirmSelectedEntry as
 * addGroupedEntryQuantity(3, 0x16, 1, 0) and reports its result as a byte.
 * @source 0x801650B4
 */
u8 addGroupedEntryQuantity(u8 arg0, u8 arg1, u8 arg2, u8 arg3);

/* @behavior queues one frontend cue/event id through the EXE-side dispatcher.
 * @source 0x8015DF18
 */
void game_queue_frontend_cue(u32 cue_id);

/* EMI-local functions. */
/* a0 carries the action id selected from masterActionBaseTable; a1 is a 0/1
 * flag (two callsites pass 0 and 1). */
void updateEntrySelectPanel(u16 action, s32 flag);
void updateEntryActionPanel(u32 arg0);
/* Draws one characterIndexTable record at the masked 16-bit coordinates (arg0, arg1);
 * arg2 is the record's first byte and arg3 the record index. */
void renderMasterListRow(u16 arg0, u16 arg1, u8 arg2, u8 arg3);
/* Draws the characterIndexTable record selected by arg2 at (arg0, arg1). */
void renderMasterSummaryPanel(u16 arg0, u16 arg1, u8 arg2);
/* Emits the shared panel strip at (arg0, arg1) sized arg2 by arg3; arg4 is
 * read from a byte global by every callsite. */
void renderPanelStrip(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);
/* Submits the record selected by arg2 at the masked coordinates (arg0, arg1);
 * arg3 is the record value byte and arg4 the record numeric row base, both
 * read as bytes/words by the callee. */
void renderEntryValueLine(u16 arg0, u16 arg1, u8 arg2, u8 arg3, u32 arg4);
void dispatchModeHandler(void);
void dispatchEntryClaimRun(void);

#endif
