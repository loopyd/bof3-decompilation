#ifndef EMI_SCENA16_00_INTERNAL_H
#define EMI_SCENA16_00_INTERNAL_H

#include "bof3/bof3.h"
#include "frontend/state.h"
#include "frontend/selection.h"
#include "gpu/palette.h"

typedef void (*Scena16Callback)(void);
typedef void (*Scena16RecordCallback)(void* record, u32 arg1);

/* @source 0x1F800000 @kind unknown — scratchpad byte that publishes the freshly
 * selected object index; the secondary controller re-reads it per row write. */
extern u8 scratchpadTypeFlagsTable;
/* @source 0x80143BB0 @kind unknown — front-end mode byte: the secondary
 * controller arms it with 2 and waits for it to leave 2. Plain byte view, the
 * same ownership as the exact scena00 sibling func_801FA27C. */
extern u8 D_80143BB0;
/* @source 0x80143C30 @kind unknown */
extern u8  GAME_FRONT_POPUP_STATE;
/* @source 0x80143C40 @kind unknown */
extern volatile u16 frontModeGate;
/* @source 0x80143F00 @kind unknown — pending world id read by the primary
 * 0x801F6D90 route switch with an unsigned halfword load. */
extern u16 D_80143F00;
/* @source 0x80143F03 @kind unknown */
extern u8  frontSideRouteState;
/* @source 0x80143F80 @kind unknown */
extern s32          D_80143F80;
/* @source 0x80145029 @kind unknown */
extern u8  frontSelection;
/* @source 0x80145988 @kind unknown */
extern volatile u8  paletteStageSerial;
/* @source 0x80146258 @kind unknown */
extern volatile u16 D_80146258;
/* @source 0x80146864 @kind unknown */
extern volatile u32 g_ScenarioProgress;
/* @source 0x80146874 @kind unknown */
extern s8  D_80146874;
/* @source 0x80146875 @kind unknown */
extern u8  D_80146875;
/* @source 0x80146876 @kind unknown */
extern u16 frontStepCountdownState;
/* @source 0x8014686C @kind unknown */
extern volatile u32 D_8014686C;
/* @source 0x80146872 @kind unknown */
extern s8  D_80146872;
/* @source 0x8014832E @kind unknown */
extern u8  D_8014832E;
/* @source 0x801492D8 @kind unknown — signed halfword channel, read with `lh`
 * by the 0x801F7230 secondary controller. */
extern s16 D_801492D8;
/* @source 0x801492DA @kind unknown */
extern s16 D_801492DA;
/* @source 0x801492DC @kind unknown */
extern s16 D_801492DC;
/* @source 0x8014932C @kind unknown */
extern volatile u16 D_8014932C;
/* @source 0x8014930C @kind unknown */
extern s32          D_8014930C;
/* @source 0x80149314 @kind unknown. This target uses the plain gate-word
 * view also declared by scena00; no asynchronous writer is evidenced. */
extern u32          renderScrollYState;
/* @source 0x80149322 @kind unknown */
extern u16          cellRefYState;
/* @source 0x80147A90 @kind unknown */
extern s32          D_80147A90;
/* @source 0x80143F1D @kind unknown. The plain cue-byte view agrees with
 * scena00; this target supplies no asynchronous writer evidence. */
extern u8  frontRequestKindState;
/* @source 0x80143FC8 @kind table — base of the 0x74-byte object rows seeded by
 * the 0x801F7230 secondary controller. */
extern u8 recordTable[];
/* @source 0x80143FCD @kind table — +5 byte field of the same object rows. */
extern u8 frontEntryHandlerState[];
/* @source 0x80143FD1 @kind table — +9 byte field of the same object rows. */
extern u8 frontEntryValueTable[];
/* @source 0x8014402C @kind table — +0x64 word field of the same object rows. */
extern u8 entryOriginXTable[];
/* @source 0x80144030 @kind table — +0x68 word field of the same object rows. */
extern u8 entryOriginYTable[];
/* @source 0x80144034 @kind table — +0x6C word field of the same object rows. */
extern u8 entryOriginZTable[];
/* @source 0x80010004 @kind unknown */
extern volatile u16 D_80010004;
/* @source 0x80010006 @kind unknown */
extern volatile u16 D_80010006;
/* @source 0x80010008 @kind unknown */
extern volatile u16 D_80010008;
/* @source 0x80010020 @kind unknown. Window selectors use a plain table view.
 * The owning image and writers of the 0x80010000 block remain unverified. */
extern u16 D_80010020;
/* @source 0x80010022 @kind unknown */
extern u16 D_80010022;
/* @source 0x80145EC4 @kind unknown — front selector pair, plain RAM (every
 * other target declares it non-volatile); the volatile view blocked the
 * original schedule around the closing calls. */
extern u32 sharedPositionXState;
/* @source 0x80145EC8 @kind unknown */
extern u32 sharedPositionYState;
/* @source 0x80149308 @kind unknown */
extern volatile u32 renderPairXState;
/* @source 0x801F854C @kind table — primary state handlers indexed by bank byte 0x6872:
 * boot, area route, secondary dispatch. */
extern Scena16Callback primaryStateTable[];
/* @source 0x801F8558 @kind table — secondary state handlers indexed by D_80146874. */
extern Scena16Callback secondaryStateTable[];
/* @source 0x801F856C @kind table — record callbacks indexed by record byte 0x7a. */
extern Scena16RecordCallback recordCallbackTable[];
/* @source 0x80181EBA @kind unknown */
/* @source 0x80181EBA @kind unknown */
extern const u8 D_80181EBA[];

void game_stop_selection_fx(u32 effect_group, s32 effect_id);
void game_queue_frontend_cue(u32 cue_id);
void startFrontendAction(u32 arg0); /* @source 0x80150224 @kind function */
void func_80154FD8(u32 arg0);
void func_80154698(void);
void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4); /* @source 0x8014F800 @kind function */
void setSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B580 @kind function */
s32  testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 @kind function */
void startFrontendSession(void); /* @source 0x8015C088 @kind function */
void func_8015C100(void);
void armEffectGroup(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80166E88 @kind function */
void func_8016C0C0(s32 arg0, s32 arg1);
void func_80161BBC(u32 slot_id);
u8   findFreeRecord(void); /* @source 0x8019601C @kind function */
void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind);
void func_801BE1B0(u32 arg0);
void dispatchSceneHandler(u32 arg0);
void func_801C601C(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C @kind function */

void dispatchRouteState(void);
void bootRouteSelection(void);
void selectRoutePendingWorld(void);
void stateRouteChannelArm(void);
void stateRouteEffectRearm(void);
void stageRoutePath2Setup(void);
void runSecondaryState2Controller(void);
void stateWindowFadeIntro(void);
void stateWindowFadeHold(void);
void dispatchSecondaryState(void);
void noopHandler(void);
void finalizeSecondaryPath(void);
void dispatchRecordCallback(void* record);
s32  noopStub(void);
void mathPaletteChannels(u32 intensity);
s32  noopStub2(s32 x, s32 y);
s32  noopStub3(s32 x, s32 y);
void copyPaletteSerial(void);
void resetEffectBank(void);
void noopHandler2(void);

#define SCENA16_PALETTE_SRC        PSX_PTR(const volatile u16, 0x80033800u)
#define SCENA16_PALETTE_DST        PSX_PTR(volatile u16, 0x80037800u)
#define SCENA16_VRAM_BASE          (0x80010000u)

/* offset is read once; this preserves its existing volatile or plain view. */
#define SCENA16_DRAW_TEXT_OFFSET(x, y, offset) \
  (drawEncodedTextAt((x), (y), 0, 0xffu, SCENA16_VRAM_BASE + (u32)(offset)))

#endif
