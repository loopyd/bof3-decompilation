#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern s16 scratchpadVectors; /* @source 0x1F800014 */
extern s16 scratchpadEdgeYState; /* @source 0x1F800016 */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 */
extern u16 projectedScreenPairState; /* @source 0x1F800034 */
extern u16 workScreenY; /* @source 0x1F800036 */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */
extern s16 sharedPositionDistanceState;

/* @source 0x801F8640
 * @behavior Projects the shared camera position and azimuth words at
 * 0x80145EC4, 0x80145EC8 and 0x80145ECE into the scratchpad vertex at
 * 0x1F800014 (x and y shifted right by 9 and biased by -0x4000, z the
 * negated signed halfword halved), passes that vertex with the scratchpad
 * screen pair at 0x1F800034 to RotTransPers, then writes the returned
 * ordering value into work word 0x60, the projected screen pair into work
 * halfwords 0x2E and 0x30, clears work byte 9 and increments work byte 1
 * through a second read of the work pointer cell at 0x1F800044. Takes no
 * arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectSharedCoordinatesInto(
    void) {
  SVECTOR* vtx;
  long* sxy;
  long depth;
  long flag;
  s32 otz;
  u16 screen_y;
  u8* record;
  u8* cursor;

  vtx = (SVECTOR*)&scratchpadVectors;
  sxy = (long*)&projectedScreenPairState;

  vtx->vx = (s16)(sharedPositionXState >> 9) - 0x4000;
  scratchpadEdgeYState = (s16)(sharedPositionYState >> 9) - 0x4000;
  scratchpadEdgeZState = (s16)(-sharedPositionDistanceState / 2);

  otz = RotTransPers(vtx, sxy, &depth, &flag);
  record = scratchpadWorkPointer;
  *(s32*)(record + 0x60) = otz;
  *(u16*)(record + 0x2e) = *(u16*)sxy;
  screen_y = workScreenY;
  *(u8*)(record + 0x09) = 0;
  cursor = scratchpadWorkPointer;
  *(u16*)(record + 0x30) = screen_y;
  cursor[1]++;
}
