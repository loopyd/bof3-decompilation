#include "bof3/bof3.h"

/* The overlay's work record is published through the scratchpad pointer cell
 * at 0x1F800044, the same cell the sibling steps of this handler table use. */
extern u8* workRecordSlot; /* @source 0x1F800044 @kind data */

/* Scratchpad screen pair the shared projector 0x801AFF04 writes and this step
 * copies into the record's halfwords +0x2E and +0x30. */
extern u16 workScreenX; /* @source 0x1F800034 @kind data */
extern u16 workScreenY; /* @source 0x1F800036 @kind data */

/* Shared scenario progress byte of the main executable that this step advances
 * once the shrinking circle is gone. */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */

/* Shared overlay helpers: the projector, the semi-transparent circle fan, the
 * full-screen colour tile that the fade step paints, and the work-record
 * sweep. */
void func_801AFF04(const void* arg0, void* arg1);
void renderGouraudFanTriangles(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4);
void renderFullscreenColorTile(void);
void stateEveryLiveLocal(void);

/* @source 0x801F3920
 * @behavior Overlay step handler, entry 3 of the local state-byte-1 handler
 *           table at 0x801F56FC that the 0x801F36A4 dispatcher indexes with
 *           byte +0x01 of the work record published at scratchpad pointer cell
 *           0x1F800044. It projects the record's cursor words at +0x34, +0x38
 *           and +0x3C through the shared projector 0x801AFF04 into the
 *           scratchpad screen pair at 0x1F800034/0x1F800036, copies that pair
 *           into the record's halfwords +0x2E (projected x) and +0x30
 *           (projected y), and paints a circle of radius halfword +0x18
 *           around it through the circle helper 0x801F3D90 with 0xFF as its
 *           inner colour argument and the record's own colour byte +0x5C as
 *           the outer colour. It then paints the full-screen colour tile
 *           0x801F3BA0 and runs the work-record sweep 0x801F3C84, subtracts
 *           two from the colour byte +0x5C, subtracts 0x0A from the radius
 *           word at +0x18 and, once that word reads zero or less, advances the
 *           shared scenario progress byte 0x80146864 by one and the record's
 *           state byte +0x01 by one. Entry 1 at 0x801F376C grows the same
 *           radius and colour byte and entry 2 at 0x801F384C holds the white
 *           circle and arms the tint triplet the fade step 0x801F3A6C fades,
 *           so this step closes that flash sequence. Takes no arguments,
 *           returns nothing and keeps the 0x20-byte frame that holds $s0 and
 *           $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWhiteCircleShrinks(void) {
  u16* screen;
  u16  screenY;
  u8*  record;
  u8*  draw;
  u8*  next;
  u8*  progress;

  screen = &workScreenX;
  func_801AFF04(workRecordSlot + 0x34, screen);
  record = workRecordSlot;
  *(u16*)(record + 0x2E) = *screen;
  screenY = workScreenY;
  *(u16*)(record + 0x30) = screenY;
  renderGouraudFanTriangles(*(s16*)(record + 0x2E), (s16)screenY, *(s16*)(record + 0x18),
                0xFF, record[0x5C]);
  renderFullscreenColorTile();
  stateEveryLiveLocal();
  draw = workRecordSlot;
  draw[0x5C] -= 2;
  next = workRecordSlot;
  *(s32*)(draw + 0x18) -= 0x0A;
  if (*(s32*)(next + 0x18) <= 0) {
    progress = &g_ScenarioProgress;
    (*progress)++;
    next[1]++;
  }
}
