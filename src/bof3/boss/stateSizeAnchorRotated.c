#include "bof3/bof3.h"

/* Work record the main program publishes through the scratchpad pointer cell
 * 0x1F800044. The original takes the pointer into a register once for the whole
 * field block below and re-reads the cell for each of the three accesses that
 * follow it, so the source names a local for the block and evaluates the cell
 * again afterwards. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared main-program readiness helper; its result is dropped here, the same
 * way the exact sibling accumulateEnemyThenRearmScratchState3BossBoss02213_800C1938
 * drops it. */
void stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* Shared main-program rectangle clear, carried by the main executable as
 * clearRenderRect(x, y, width, height). */
void clearRenderRect(s16 x, s16 y, s16 w, s16 h); /* @source 0x8014E564 */

/* Shared main-program sound-cue dispatcher, carried by the main executable as
 * dispatchSoundCue(cue_id). */
void queueFrontendCue(u32 cue_id); /* @source 0x8015DF18 */

/* This payload's rotated-quad draw pass: it samples the texture page at
 * (0x340, 0x100) through GetTPage, takes the drawn quad's size from record
 * words +0x0C/+0x10, its anchor from +0x18/+0x1C and its spin from the byte it
 * is handed, and gives the quad the 0xBF-by-0x68 texture UV rectangle. */
void renderSpinQuad(u8 spin); /* @source 0x800C23D4 */

/* @source 0x800C1A78
 * @behavior Rotating-quad step of this overlay: it runs the shared readiness
 * helper at 0x8014DAEC with its result dropped, clears the 0xC0-by-0x100
 * rectangle at (0x340, 0x100) through the shared rectangle clear at 0x8014E564
 * -- the same texture page the draw pass it ends with samples -- and then seeds
 * the scratch work record published through the pointer cell 0x1F800044. It
 * first lifts that record's staged anchor halfwords +0x2E and +0x30, sign
 * extending both into the drawn-quad anchor words +0x18 and +0x1C, and then
 * overwrites them: the quad size words +0x0C and +0x10 take 0xBE and 0x68, byte
 * +0x0A takes 1, word +0x20 takes zero, and the staged anchor halfwords take
 * 0x64 and 0x50. Bits 0x8 and 0x80 of record byte +0x24 are raised, sound cue
 * 0x602 goes through the shared cue dispatcher at 0x8015DF18, the draw pass at
 * 0x800C23D4 runs on record byte +0x09 as the quad's spin, and byte +0x03 of
 * the record is incremented to advance the step state. Both staged-anchor
 * stores read before they are overwritten, so the copy is a save of the anchor
 * this step draws with rather than a re-read of the new values. The flag update
 * re-reads the pointer cell into `record` after the field stores, which is the
 * load this body keeps in $a1 while the field block keeps $v0. Roles of words
 * +0x0C/+0x10 as the quad's size and of +0x18/+0x1C as its anchor come from the
 * draw pass itself. No word of this payload holds this function's address and
 * no `jal` reaches it, so the main program reaches it through the overlay entry
 * point; prologue and return path alone place its boundary. Same body shape as
 * the function at 0x800C1978 of BIN/BOSS/BOSS012.EMI#16, which clears 0x80
 * instead of 0xC0, cues 0x601 instead of 0x602, stores its staged anchor pair
 * 0x32 and 0x41 and leaves record byte +0x03 at 2 instead of incrementing it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSizeAnchorRotated(
    void) {
  typedef struct {
    u8 unk_00[10];
    u8 spinStep;
    u8 unk_0B;
    s32 width;
    s32 height;
    u8 unk_14[4];
    s32 anchorX;
    s32 anchorY;
    u32 spin;
    u8 unk_24[10];
    s16 stagedX;
    s16 stagedY;
  } QuadWork;
  QuadWork *work;
  u8 *record;
  s32 anchor_x;
  s32 anchor_y;

  stepActiveWorkSequence();
  clearRenderRect(0x340, 0x100, 0xC0, 0x100);

  work = (QuadWork *)scratchpadWorkPointer;
  anchor_x = work->stagedX;
  anchor_y = work->stagedY;
  work->width = 0xBE;
  work->height = 0x68;
  work->stagedX = 0x64;
  work->spinStep = 1u;
  record = scratchpadWorkPointer;
  work->spin = 0u;
  work->stagedY = 0x50;
  work->anchorX = anchor_x;
  work->anchorY = anchor_y;
  FIELD_REF(u8, record, 0x24u) |= 0x88u;
  queueFrontendCue(0x602u);
  renderSpinQuad(scratchpadWorkPointer[9]);
  scratchpadWorkPointer[3]++;
}
