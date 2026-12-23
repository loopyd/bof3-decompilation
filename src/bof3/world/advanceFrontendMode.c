#include "bof3/bof3.h"

/* One 0x28-byte record of the shared main-RAM table published through the
 * pointer cell at 0x801F629C and counted by the signed byte at 0x801F6298.
 * Each record carries one leading halfword, twelve position halfwords at
 * +0x02..+0x18 (four groups of three), three velocity halfwords at
 * +0x1A/+0x1C/+0x1E and eight trailing bytes. */
typedef struct AdvanceFrontendModeRecord {
  u16 unk_00;
  u16 pos[12];
  u16 vel[3];
  u8  unk_20[8];
} AdvanceFrontendModeRecord;

/* Shared front-end mode byte, halfword countdown and state byte. The switch
 * reads the mode byte signed through a cast and every arm stores it back as a
 * plain byte. */
extern u8  fairyProgress; /* @source 0x801448EC @kind data */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind data */
extern u8  uiMode; /* @source 0x801448EB @kind data */

/* Shared progress, gate and effect bytes the arms test and arm. */
extern u8 D_80146867;  /* @source 0x80146867 @kind data */
extern u8 viewGateState;  /* @source 0x80149332 @kind data */
extern u8 D_80147B67;  /* @source 0x80147B67 @kind data */
extern u8 D_80143FC0;  /* @source 0x80143FC0 @kind data */

/* Shared pair of words the countdown arms publish at 0x80149308/0x8014930C
 * together with the page field at 0x8014932E, seeded from the two shared
 * word pairs at 0x80147B24/0x80147B28 and 0x80145EC4/0x80145EC8 and the two
 * page bytes 0x80181BD7/0x80181BD8. */
extern s32 renderPairXState; /* @source 0x80149308 @kind data */
extern s32 D_8014930C; /* @source 0x8014930C @kind data */
extern s16 viewScaleState; /* @source 0x8014932E @kind data */
extern s32 D_80147B24; /* @source 0x80147B24 @kind data */
extern s32 basePointYState; /* @source 0x80147B28 @kind data */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */
extern u8  D_80181BD7; /* @source 0x80181BD7 @kind data */
extern u8  D_80181BD8; /* @source 0x80181BD8 @kind data */

/* Shared flag bank the release arm clears bit 0x1D of. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind unknown */

/* Shared 0x74-byte-stride front-end record table the mode-4 arm seeds. */
extern u8 recordTable; /* @source 0x80143FC8 @kind unknown */

/* Local overlay record-table count, base pointer cell and page-latch byte. */
extern s8 D_801F6298[]; /* @source 0x801F6298 @kind unknown */
extern u8* D_801F629C;  /* @source 0x801F629C @kind data */
extern u8  D_801F629B;  /* @source 0x801F629B @kind unknown */

/* Shared bytes the record walk decrements by four and the release arm clears. */
extern u8 D_80147AB5; /* @source 0x80147AB5 @kind data */
extern u8 D_80147AB6; /* @source 0x80147AB6 @kind data */
extern u8 D_80147AB7; /* @source 0x80147AB7 @kind data */
extern u8 selectedWorkRecordTable; /* @source 0x80147A58 @kind data */

/* Shared next primary state and substate bytes the closing arm seeds. */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */

/* Shared main-executable services: the flag-bit setter and clearer, the cue
 * requesters, the distance pair helper, the overlay release helper and the
 * front-end record allocator. */
/* @source 0x8015B580 */
void setSharedFlagBit(void* flag_bank, u8 bit_index);
/* @source 0x8015C058 */
void releaseFrontendOverlay(void);
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */
/* @source 0x8015477C */
s32  sampleMapHeight(s32 arg0, s32 arg1);
void func_80154FD8(u32 arg0);
/* @source 0x8015507C */
void activateCellPrimitives(s32 arg0, s32 arg1);
/* @source 0x8019601C */
s32  findFreeRecord(void);
void func_801C601C(u32 arg0);

/* @source 0x801F50F0
 * @behavior Overlay front-end mode stepper referenced from the main
 *           executable's overlay entry table, taking no arguments. It switches
 *           on the signed shared front-end mode byte 0x801448EC with a
 *           ten-entry table covering modes 0 to 9; modes 6 to 8 fall through
 *           without a store. Mode 0 decrements the shared countdown halfword
 *           0x801448EE and, at zero, publishes the shared words 0x80147B24 and
 *           0x80147B28 into 0x80149308/0x8014930C, the page byte 0x80181BD7
 *           shifted left three into halfword 0x8014932E and increments the
 *           mode byte. Mode 1 waits for gate byte 0x80149332 to clear, runs
 *           func_801C601C on the selector byte 0x80147B67 minus one, stores 4
 *           into 0x80143FC0 and 1 into 0x80146867 and increments the mode
 *           byte. Mode 2 waits for 0x80146867 to read 2, clears it, and either
 *           jumps the mode byte to 4 when 0x80147B67 reads 9 or publishes the
 *           word pair 0x80145EC4/0x80145EC8 into 0x80149308/0x8014930C with
 *           page byte 0x80181BD8 shifted left three and increments the mode
 *           byte. Mode 3 waits for 0x80149332 to clear, hands the published
 *           word pair to sampleMapHeight, passes the signed halfword of its
 *           answer to func_80154FD8, clears mode and state bytes 0x801448EC
 *           and 0x801448EB and calls releaseFrontendOverlay. Mode 4 waits for
 *           0x80146867 to read 4, allocates a front-end record index through
 *           findFreeRecord and, unless that answer is 0xFF, seeds the
 *           0x74-byte-stride row at 0x80143FC8 with word 0x218000 at +0x34,
 *           word 0x2F8000 at +0x38, byte 0 to 1, byte 5 to 0x35 and the signed
 *           halfword of sampleMapHeight(row word +0x34, 0x2F8000) at +0x3C;
 *           every path then stores 0x1E into the countdown 0x801448EE, 5 into
 *           the mode byte and 0x41 into the low half of 0x801F629B while
 *           clearing its high nibble. Mode 5 decrements the countdown
 *           halfword: at zero it clears bank bit 0x1D of 0x80144F28 through
 *           setSharedFlagBit, runs activateCellPrimitives(0x20, 0x2F), clears 0x80147A58,
 *           reloads the countdown with 0x1E and moves the mode byte to 9;
 *           otherwise it walks the signed count at 0x801F6298 records of the
 *           0x28-byte table published at 0x801F629C, adding each record's
 *           signed high byte of velocity halfwords +0x1A, +0x1C and +0x1E to
 *           each of its four three-halfword positions at +0x02..+0x18, and
 *           then decrements 0x80147AB5, 0x80147AB7 and 0x80147AB6 by four.
 *           Mode 9 decrements the countdown halfword and, at zero, clears the
 *           mode and state bytes and stores 3 and 0 into the shared primary
 *           state bytes 0x80146874 and 0x80146875. Takes no arguments, returns
 *           nothing and keeps a 0x18-byte frame holding $s0 and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * First-seed shape: written from the original bytes with the countdown pointer
 * idiom of the exact sibling callSharedModeTable at 0x801F3FF8 in
 * emi/world01/area052/13. The record walk uses a 0x28-byte record pointer type
 * with an explicit zero-count guard and a do-while loop over an array view of
 * D_801F6298, which matched the original folded lui/lb count reload and the
 * rec+0x18-anchored field displacements on the second gate.
 */
void advanceFrontendMode(void) {
  u8  i;
  u8  slot;
  u32 w0;
  u32 w1;
  u32 page;
  u8  adv;
  u8* row;
  AdvanceFrontendModeRecord* records;

  switch ((s8)fairyProgress) {
  case 0:
    {
      u16* countdown = &frontendCountdownState;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        w0 = D_80147B24;
        w1 = basePointYState;
        adv = (u8)(fairyProgress + 1);
        page = D_80181BD7 << 3;
        renderPairXState = w0;
        D_8014930C = w1;
        viewScaleState = page;
        fairyProgress = adv;
      }
    }
    break;
  case 1:
    if (viewGateState == 0) {
      u8* mode;

      func_801C601C((u8)(D_80147B67 - 1));
      mode = &fairyProgress;
      D_80143FC0 = 4;
      D_80146867 = 1;
      (*mode)++;
    }
    break;
  case 2:
    {
      u8* gate;

      gate = &D_80146867;
      if (*gate == 2) {
        *gate = 0;
        if (D_80147B67 == 9) {
          fairyProgress = 4;
        } else {
          u8* mode;

          mode = &fairyProgress;
          renderPairXState = sharedPositionXState;
          D_8014930C = sharedPositionYState;
          viewScaleState = D_80181BD8 << 3;
          (*mode)++;
        }
      }
    }
    break;
  case 3:
    if (viewGateState == 0) {
      func_80154FD8((s16)sampleMapHeight(renderPairXState, D_8014930C));
      fairyProgress = 0;
      uiMode = 0;
      releaseFrontendOverlay();
    }
    break;
  case 4:
    if (D_80146867 == 4) {
      u8* latch;

      slot = (u8)findFreeRecord();
      if (slot != 0xFF) {
        row = &recordTable + (u32)slot * 0x74;
        *(s32*)(row + 0x34) = 0x218000;
        row[0] = 1;
        row[5] = 0x35;
        *(s32*)(row + 0x38) = 0x2F8000;
        *(s32*)(row + 0x3C) =
            (s16)sampleMapHeight(*(s32*)(row + 0x34), 0x2F8000);
      }
      frontendCountdownState = 0x1E;
      fairyProgress = 5;
      latch = &D_801F629B;
      *latch = (u8)((*latch & 0xF0) | 0x41);
    }
    break;
  case 5:
    {
      u16* countdown = &frontendCountdownState;
      u8*  delta;

      *countdown = *countdown - 1;
      if (*countdown != 0) {
        records = (AdvanceFrontendModeRecord*)D_801F629C;
        i = 0u;
        if (D_801F6298[0] > 0) {
          do {
            records->pos[0] = (u16)(records->pos[0] +
                                    (((s16)records->vel[0]) >> 8));
            records->pos[1] = (u16)(records->pos[1] +
                                    (((s16)records->vel[1]) >> 8));
            records->pos[2] = (u16)(records->pos[2] +
                                    (((s16)records->vel[2]) >> 8));
            records->pos[3] = (u16)(records->pos[3] +
                                    (((s16)records->vel[0]) >> 8));
            records->pos[4] = (u16)(records->pos[4] +
                                    (((s16)records->vel[1]) >> 8));
            records->pos[5] = (u16)(records->pos[5] +
                                    (((s16)records->vel[2]) >> 8));
            records->pos[6] = (u16)(records->pos[6] +
                                    (((s16)records->vel[0]) >> 8));
            records->pos[7] = (u16)(records->pos[7] +
                                    (((s16)records->vel[1]) >> 8));
            records->pos[8] = (u16)(records->pos[8] +
                                    (((s16)records->vel[2]) >> 8));
            records->pos[9] = (u16)(records->pos[9] +
                                    (((s16)records->vel[0]) >> 8));
            records->pos[10] = (u16)(records->pos[10] +
                                     (((s16)records->vel[1]) >> 8));
            records->pos[11] = (u16)(records->pos[11] +
                                     (((s16)records->vel[2]) >> 8));
            records++;
            i += 1u;
          } while (i < D_801F6298[0]);
        }
        delta = &D_80147AB5;
        *delta -= 4;
        D_80147AB7 -= 4;
        D_80147AB6 -= 4;
      } else {
        setSharedFlagBit((u8*)countdown + 0x63A, 0x1D);
        activateCellPrimitives(0x20, 0x2F);
        selectedWorkRecordTable = 0;
        *countdown = 0x1E;
        fairyProgress = 9;
      }
    }
    break;
  case 9:
    {
      u16* countdown = &frontendCountdownState;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        fairyProgress = 0;
        uiMode = 0;
        D_80146874 = 3;
        D_80146875 = 0;
      }
    }
    break;
  }
}
