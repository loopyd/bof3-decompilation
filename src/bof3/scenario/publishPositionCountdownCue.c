#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
extern u8* D_801FDFC0;

void setupBlockSlotBounds(u8* block);
void queueFrontendCue(u32 cue);
/* Shared distance helper of the main executable, outside this payload.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F78B0
 * @behavior Entry 0 of the two-word overlay handler run based at 0x801FDD98.
 * It reads the scratchpad work object's position words at 0x34 and 0x38 and
 * calls the shared distance helper at 0x8015477C, then through a second read of
 * the pointer cell publishes the shared 0x800E4C24 block's address into the
 * overlay cell at 0x801FDFC0, stores the distance shifted left by 16 into the
 * work object's word at 0x3C, copies the work word at 0x34 into 0x800E4C24 and
 * the work word at 0x38 into 0x800E4C28, zeroes the halfword at 0x800E5134 and
 * stores the re-read work word at 0x3C plus 0x2000000 into 0x800E4C2C. It then
 * calls the block setup pass at 0x801F90F4 with the block base, arms the work
 * object's countdown word at 0x0C with 0x28, increments its byte at 0x02 and
 * calls the shared cue dispatcher at 0x8015DF18 with cue 0x209. Takes no
 * arguments, returns nothing, and its 0x28-byte frame keeps $ra at 0x20 with
 * 0x10 bytes of stack left untouched.
 * @status partial
 * @match 95.45
 * @residual Prologue stack adjustment and the block-pointer store are scheduled one slot later than the original.
 */
void publishPositionCountdownCue(void) {
  u8* work;
  u8* saved;
  u8* advance;
  u8* block;
  s32 distance;
  /* Frame reservation only: the original owns 0x10 bytes of stack that no
   * instruction touches, so no use is made of this region. */
  u32 pad[4];

  work = workPointerCell;
  distance = sampleMapHeight(*(s32*)(work + 0x34), *(s32*)(work + 0x38));
  saved = workPointerCell;
  block = PSX_PTR(u8, 0x800E4C24u);
  *(s32*)(saved + 0x3C) = distance << 16;
  *(s32*)(block + 0) = *(s32*)(saved + 0x34);
  D_801FDFC0 = block;
  PSX_REF(s32, 0x800E4C28u) = *(s32*)(saved + 0x38);
  PSX_REF(s32, 0x800E4C2Cu) = *(s32*)(saved + 0x3C) + 0x2000000;
  PSX_REF(u16, 0x800E5134u) = 0;
  setupBlockSlotBounds(block);
  advance = workPointerCell;
  *(s32*)(advance + 0x0C) = 0x28;
  advance[2]++;
  queueFrontendCue(0x209);
}
