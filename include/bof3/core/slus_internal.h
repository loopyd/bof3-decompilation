#ifndef SLUS_004_22_INTERNAL_H
#define SLUS_004_22_INTERNAL_H

#include "bof3/bof3.h"
#include "data/equipment.h"
#include "loader/emi.h"
#include "frontend/state.h"

#include "bof3/core/slus_symbols.h"

typedef struct GameCallbackSlot {
  u16               state;
  u16               countdown;
  GameCallbackEntry callback;
  s32               thread_id;
  u32               unk_0c;
  u32               open_arg;
  u8                pad_14[0x30];
  u32               open_arg_2;
  u8                pad_48[0x38];
} GameCallbackSlot;
ASSERT_SIZE(GameCallbackSlot, 0x80);

enum {
  GAME_CALLBACK_SLOT_STATE_EMPTY = 0,
  GAME_CALLBACK_SLOT_STATE_YIELD = 1,
  GAME_CALLBACK_SLOT_STATE_OPEN = 2,
  GAME_CALLBACK_SLOT_STATE_SWITCH = 4,
  GAME_CALLBACK_SLOT_STATE_IDLE = 0x7f,
};

/* @source 0x8018B308 @kind unknown */
extern s16 channelProgramState;
/* @source 0x8018B310 @kind unknown */
extern s16 channelToneState;
/* @source 0x8018B314 @kind unknown */
extern s16 channelNoteState;
/* @source 0x8018B318 @kind unknown */
extern s16 channelVoiceState;
/* @source 0x8018B31C @kind unknown */
extern s16 keyOnResultState;
/* @source 0x8018B320 @kind unknown */
extern s16 channelFineState;
/* @source 0x8018B324 @kind unknown */
extern s16 channelLeftVolumeState;
/* @source 0x8018B328 @kind unknown */
extern s16 channelRightVolumeState;
/* @source 0x8018B32C @kind unknown */
extern s16 baseFadeState;
/* @source 0x8018B330 @kind unknown */
extern s16 innerProgramState;
/* @source 0x8018B338 @kind unknown */
extern s16 innerToneState;
/* @source 0x8018B33C @kind unknown */
extern s16 innerNoteState;
/* @source 0x8018B340 @kind unknown */
extern s16 innerVoiceState;
/* @source 0x8018B344 @kind unknown */
extern s16 innerVoiceHandleState;
/* @source 0x8018B348 @kind unknown */
extern s16 innerFineState;
/* @source 0x8018B34C @kind unknown */
extern s16 innerLeftVolumeState;
/* @source 0x8018B350 @kind unknown */
extern s16 innerRightVolumeState;
/* @source 0x8018B354 @kind unknown */
extern s16 innerFadeState;
/* @source 0x8018B358 @kind unknown */
extern s16 middleProgramState;
/* @source 0x8018B360 @kind unknown */
extern s16 middleToneState;
/* @source 0x8018B364 @kind unknown */
extern s16 middleNoteState;
/* @source 0x8018B368 @kind unknown */
extern s16 middleVoiceState;
/* @source 0x8018B36C @kind unknown */
extern s16 middleVoiceHandleState;
/* @source 0x8018B370 @kind unknown */
extern s16 middleFineState;
/* @source 0x8018B374 @kind unknown */
extern s16 middleLeftVolumeState;
/* @source 0x8018B378 @kind unknown */
extern s16 middleRightVolumeState;
/* @source 0x8018B37C @kind unknown */
extern s16 middleFadeState;
/* @source 0x8018B380 @kind unknown */
extern s16 outerProgramState;
/* @source 0x8018B388 @kind unknown */
extern s16 outerToneState;
/* @source 0x8018B38C @kind unknown */
extern s16 outerNoteState;
/* @source 0x8018B390 @kind unknown */
extern s16 outerVoiceState;
/* @source 0x8018B394 @kind unknown */
extern s16 outerVoiceHandleState;
/* @source 0x8018B398 @kind unknown */
extern s16 outerFineState;
/* @source 0x8018B39C @kind unknown */
extern s16 outerLeftVolumeState;
/* @source 0x8018B3A0 @kind unknown */
extern s16 outerRightVolumeState;
/* @source 0x8018B3A4 @kind unknown */
extern s16 outerFadeState;
/* @source 0x8018B30C @kind unknown */
extern s16 cueVabIdState;
/* @source 0x8018B3D8 @kind unknown */
extern s16 cueLeftVolumeState;
/* @source 0x8018B3DC @kind unknown */
extern s16 cueRightVolumeState;
/* @source 0x8018B3E4 @kind unknown */
extern s16 cueLayerCountState;
/* @source 0x8018B3E8 @kind unknown */
extern u16 currentCueArbitrationState;
/* @source 0x8018B3EC @kind unknown */
extern u16 previousCueArbitrationState;
/* @source 0x8018B3F0 @kind unknown */
extern u16 acceptedCueVoiceState;
/* @source 0x8018B3F4 @kind unknown */
extern s16 cueVolumeEnableState;
/* @source 0x8018B404 @kind unknown */
extern s16 currentCueRowState;
/* @source 0x8018B408 @kind unknown */
extern s16 currentCueHandlerState;
/* @source 0x8018232A @kind unknown */
extern s8  cueVoiceGateState;
/* @source 0x8018232C @kind table */
extern void (*soundCueHandlerTable[])(u32);
/* @source 0x8018E140 @kind unknown */
extern s32 voiceKeyStatusTable[];

/* @source 0x801C8964 @kind table */
extern const ItemObject      ITEM_OBJECTS[];
/* @source 0x801C90DC @kind table */
extern const WeaponObject    WEAPON_OBJECTS[];
/* @source 0x801C98A4 @kind table */
extern const ArmorObject     ARMOR_OBJECTS[];
/* @source 0x801C9E7C @kind table */
extern const AccessoryObject ACCESSORY_OBJECTS[];
/* @source 0x801C8FDC @kind table */
extern const KeyItemObject   KEY_ITEM_OBJECTS[];

/* @source 0x8014ED6C @kind unknown */
void frontLocalModeCallback(void);

#define GAME_CALLBACK_FORCE_SWITCH ((s32)0xff000000u)

/* Fixed-address EMI stream data. The raw literals live only here; function
 * bodies reference these named accessors. */
#define EMI_STREAM_INDEX_HINT PSX_REF(volatile u8, 0x80145024u)

/* Scratchpad cell holding the pointer to the active work record. */
/* @source 0x1F800044 @kind data */
extern u8* g_game_work;

#endif
