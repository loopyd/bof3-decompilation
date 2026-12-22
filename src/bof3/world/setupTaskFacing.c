#include "bof3/bof3.h"

extern u8 frontSideRouteState;
extern u8 exeFlagBank[]; /* @source 0x80144F28 */
extern u8 D_80146866;
extern u8 D_80146867;
extern u8 D_80147ACC;
extern u8 D_80147B64;
extern u8 D_801F3FB4[];
extern u8 D_801F3FB5[];
extern u8 D_801F3FBC[];
extern u8 D_801F3FBD[];
extern u16 D_80147A8C;
extern u16 D_80147A8E;
extern u16 D_80147A90;
extern u16 D_80147A92;
extern u16 workDistanceState; /* @source 0x80147A96 */
extern u16 D_80147B24;
extern u16 D_80147B26;
extern u16 basePointYState; /* @source 0x80147B28 */
extern u16 D_80147B2A;
extern u16 D_80147B2E;

void clearSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5A8 */
void queueTaskFacingMarkers(void);

/* @source 0x801F2CB0
 * @behavior Prepares the overlay's task-facing state from the shared mode byte
 *           frontSideRouteState. Modes 0 and 2 clear the task mode bytes D_80146866 and
 *           D_80146867 and clear event flags 0x16 and 0x17 of the exeFlagBank
 *           flag bank. Mode 1 reads the mode byte D_80146867 and seeds the two
 *           0x98-byte-stride task records: the record at D_80147A8C takes
 *           0x8000 in its first and third halfwords, the two bytes of the
 *           two-byte choice entry of table D_801F3FB4/D_801F3FB5 in its second
 *           and fourth halfwords, 0x80 in its +0x0A halfword and bit 0x80 in
 *           flag byte D_80147ACC, while the record at D_80147B24 takes the same
 *           layout with the bytes of table D_801F3FBC/D_801F3FBD indexed by the
 *           mode's bits 4-5 and flag byte D_80147B64, and then queues that
 *           frame's facing markers through queueTaskFacingMarkers. Every other
 *           mode returns without changes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupTaskFacing(void) {
  u8 mode;

  mode = frontSideRouteState;
  if (mode == 0 || mode == 2) {
    D_80146866 = 0;
    D_80146867 = 0;
    clearSharedFlagBit((u32)exeFlagBank, 0x16);
    clearSharedFlagBit((u32)exeFlagBank, 0x17);
    return;
  }
  if (mode == 1) {
    u8 second;
    u8 first = D_801F3FB4[(D_80146867 & 3) * 2];

    D_80147A8C = 0x8000;
    D_80147A8E = first;
    second = D_801F3FB5[(D_80146867 & 3) * 2];
    D_80147A90 = 0x8000;
    D_80147A92 = second;
    workDistanceState = 0x80;
    D_80147ACC |= 0x80;
    D_80147B26 = D_801F3FBC[((D_80146867 & 0x30) >> 4) * 2];
    D_80147B24 = 0x8000;
    D_80147B2A = D_801F3FBD[((D_80146867 & 0x30) >> 4) * 2];
    basePointYState = 0x8000;
    D_80147B2E = 0x80;
    D_80147B64 |= 0x80;
    queueTaskFacingMarkers();
  }
}
