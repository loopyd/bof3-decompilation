#ifndef EMI_WORLD00_AREA026_13_INTERNAL_H
#define EMI_WORLD00_AREA026_13_INTERNAL_H

#include "bof3/bof3.h"

/* Screen-projected point pair used by the area's rotating ring: the eight-byte
 * stride is proven by renderFlatTriangleRing (projected centre at +0x00, current ring
 * point at +0x08 of one address-taken local). */
typedef struct World00Area026ScreenPoint {
  u16 x;
  u16 y;
  u16 z;
  u16 pad;
} World00Area026ScreenPoint;

/* Front-end record table at 0x80143FC8 — 0x74 bytes per record (the original
 * scales the allocator index by `0x74`). Only the occupancy byte at 0x00, the
 * byte at 0x05 and the geometry words at 0x34/0x38/0x3C are proven for this
 * target. */
typedef struct World00Area026Record {
  u8  flags_00;
  u8  unk_01[4];
  u8  unk_05;
  u8  pad_06[0x2e]; /* 0x06 - 0x33 */
  s32 unk_34;
  s32 unk_38;
  s32 unk_3C;
  u8  pad_40[0x34]; /* 0x40 - 0x73 */
} World00Area026Record;

/* @source 0x80143FC8 @kind bss — front-end record table holding the area's
 * spawned effect/trail records. */
extern World00Area026Record recordTable[];
/* @source 0x8014686C @kind unknown */
extern volatile u32 D_8014686C;
/* @source 0x8014932A @kind bss — area counter; stepped by +/-0x14 via the
 * counter advance/retreat pair and cleared by resetCounter. */
extern volatile u16 selectionCounter;
/* @source 0x80149333 @kind unknown */
extern volatile u8  D_80149333;
/* @source 0x80146864 @kind unknown */
extern volatile u8 g_ScenarioProgress;
/* @source 0x801490A8 @kind unknown */
extern u16 areaStatusCode;
/* @source 0x801490C7 @kind unknown */
extern s8 areaMode;
/* @source 0x801F4CDC @kind table */
extern u16 callWorkStepTable5[];
/* @source 0x80144F5A @kind unknown */
extern u8 D_80144F5A;
/* @source 0x80145E90 @kind unknown — work base published as the scratchpad
 * work cursor by publishFromModeTable. */
extern u8 partyWorkRecordTable[];
/* @source 0x80145EBE @kind unknown */
extern s16 recordPosXTable;
/* @source 0x80145EC0 @kind unknown */
extern s16 recordPosYTable;
/* @source 0x801F4CE0 @kind table — byte table the front-end record seeder
 * publishFromModeTable indexes with the party selector byte at 0x80144F5A for
 * the record word +0x10 it forwards to seedFrontendRecord. */
extern u8 partyRecordValueTable[];
/* @source 0x801F33EC @kind table — the overlay's entry-mode dispatch table:
 * the entry dispatcher selects one handler with the scratch cursor's mode byte
 * at offset 1. */
extern void (*workStepHandlers[])(void);
/* @source 0x801F33FC @kind table — four signed ring x offsets (1, -1, -1, 1)
 * stepped with the four ring angles by dispatchRingSteps. */
extern s32 ringOffsetXTable[];
/* @source 0x801F340C @kind table — four signed ring y offsets (1, 1, -1, -1)
 * paired with ringOffsetXTable by dispatchRingSteps. */
extern s32 ringOffsetYTable[];
/* @source 0x1F800044 @kind unknown — scratchpad work cursor. */
extern u8* scratchpadWorkPointer;

void game_stop_selection_fx(u32 effect_group, s32 effect_id);
void setSharedFlagBit(void* arg0, u8 bit_index);
void clearSharedFlagBit(void* arg0, u8 bit_index);
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4);
/* @behavior shared scenario reward gate: reports the state of the (group, id)
 * pair selected by the first two bytes of the four-byte ability id.
 * @source 0x801650B4
 */
u8 addGroupedEntryQuantity(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
/* @source 0x8015DF18 @kind unknown — shared frontend cue dispatcher called by
 * the work-cursor service step with cue id 0x20D. */
void queueFrontendCue(u16 arg0);

/* @source 0x8019601C — front-end record allocator: returns the index of the
 * next free 0x74-byte record at 0x80143FC8, or 0xFF when the table is full. */
u8 findFreeRecord(void);
/* @source 0x8015477C — shared distance helper over the word pair passed as
 * (x, z); the result is published as a 0x10000-scaled record word. */
s16 sampleMapHeight(s32 arg0, s32 arg1);

void copyWorkareaFieldsMode(void); /* @source 0x801F2C48 */
/* @source 0x801AFE18 — shared projection setup consuming a 0x20-byte stack
 * scratch area; only a0 is live at the call site. */
void func_801AFE18(void* arg0);
/* @source 0x801F2D5C @kind unknown — local four-entry ring dispatcher fed the
 * work-cursor record centre block at +0xC and its +0x1C scale word. */
void dispatchRingSteps(u32* arg0, u32 arg1);
/* @source 0x8017A954 — shared libgpu POLY_F3 setter (four-word packet, code
 * 0x20) verified in the shipped executable; absent from the SDK map, so it
 * stays target-local. */
void initFlatTrianglePacket(void* arg0);
/* @source 0x801AFF04 — shared projector from a three-word point to a screen
 * halfword pair. */
void func_801AFF04(const void* arg0, void* arg1);
/* @source 0x801782FC/0x801783C8 — shared angular helpers. */
s32 mathSineFixed(s32 arg0);
s32 mathCosineFixed(s32 arg0);
/* @source 0x80155A08 — shared grid-cell primitive linker: links the current
 * primitive cursor into the cell list and advances it by the passed size. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void renderFlatTriangleRing(VECTOR* center, s32 scale, s32 start_angle, s32 xofs,
                   s32 yofs);
void selectModeTableProgress(void);
void resetStateSelectProgress(void);

void stateFlagBit29Clear(void);
void stateFlagBit29(void);
void stateFlagBit28(void);
void stateClearFlag28(void);

#endif
