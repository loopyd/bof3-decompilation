#include "bof3/bof3.h"

/* Byte +0 of every 0x140-byte-stride local work record based at 0x80145E90:
 * nonzero marks a live record. Splat binds the address through this target's
 * generated undefined_syms_auto.txt.
 * @source 0x80145E90 @kind data
 */
extern u8 partyWorkRecordTable[];

/* Byte +9 of the same records: the scale its two position words are multiplied
 * by before they are compared.
 * @source 0x80145E99 @kind data
 */
extern u8 workRecordScaleState[];

/* Word +0xC of the same records: the first position word. Addressed through a
 * byte offset so each word keeps its own symbol base and re-materialises $at
 * per access, as the original does.
 * @source 0x80145E9C @kind data
 */
extern u8 scaledPositionXState[];

/* Word +0x10 of the same records: the second position word, scaled by the same
 * byte. */
extern u8 scaledPositionYState[]; /* @source 0x80145EA0 @kind data */

/* Word +0x34 of the same records: the base the scaled first position word is
 * added to. */
extern u8 sharedPositionXState[]; /* @source 0x80145EC4 @kind data */

/* Word +0x38 of the same records: the base the scaled second position word is
 * added to. */
extern u8 sharedPositionYState[]; /* @source 0x80145EC8 @kind data */

/* Byte +0x70 of the same records: the box radius in half world units, so it is
 * compared as (radius + 2) << 15.
 * @source 0x80145F00 @kind data
 */
extern u8 recordRadiusTable[];

/* Record count of the same table; the shared map binds the address. */
extern u8 D_80146254;

/* The frame slot is a reconstruction of a declaration the original translation
 * unit carried but whose emitted code never references it: this body needs no
 * storage of its own, the prologue is a bare addiu $sp,-0x8 and the epilogue a
 * bare addiu $sp,0x8, and no instruction in the 0x10C original bytes touches a
 * $sp offset. Declaring one 8-byte local restores that reservation; the name
 * and type are a reconstruction choice constrained only by the slot size. A
 * payload cmp against the area086 twin at 0x801F34F8 proved 266 of 268 bytes
 * equal, the two differing bytes being the absolute jump target that shifts by
 * the 0x6EC span delta, so the clone adapter was declined and this body keeps
 * the twin's proven statement order. Flagged for independent review; removing
 * the declaration leaves only the frame-size residual.
 */
/* @source 0x801F3BE4
 * @behavior Scans the byte record count at 0x80146254 entries of the
 *           0x140-byte-stride local work table based at 0x80145E90 and returns
 *           the index of the first live record whose scaled position lies
 *           within its own radius of the point the two arguments describe. A
 *           record is live when its leading byte is nonzero. For a live record
 *           its +0xC and +0x10 words are multiplied by its +9 scale byte, the
 *           products are added to its +0x34 and +0x38 words, and each sum is
 *           compared with the matching argument shifted to 16.16; the record
 *           matches when both absolute differences are below (radius byte
 *           +0x70 + 2) << 15. The index is returned as a signed byte, and -1
 *           when the count is zero or no record matches. The arguments are read
 *           as narrow values, no call is made, and the frame holds only a
 *           reconstruction slot no instruction touches. The payload span
 *           0x801F3BE4-0x801F3CEF is one complete function with its own 0x8-byte
 *           frame and one jr $ra epilogue, so data and carve are ineligible.
 * @status partial
 * @match 59.70
 * @residual 40 of 67 instructions match at the original 268 bytes. The body,
 *           frame, loop control and every access agree; the first difference is
 *           at +0x0014 (instruction 5), where the original clears the record
 *           index in $t0 and this build clears it in $t2. The original keeps the
 *           index in $t0, the loop bound in $t1 and the shifted first argument in
 *           $t2 while this build holds them in $t2, $t3 and $a0; the scale,
 *           first product, origin words and radius registers differ with it.
 *           Declaration order, parameter width, shift placement, inline second
 *           product, separate second-product local and statement order were all
 *           measured, and every cleaner shape scored lower at the same or
 *           greater size, so the residual is the compiler's local-alloc
 *           tie-break rather than a statement-shape difference.
 */
s8 queryLiveRecordIndex(s16 x, s16 y) {
  u32 unusedFrameSlot[2];
  s32 i;
  s32 offset;
  s32 count;
  s32 limit;
  s32 fx;
  s32 fy;
  s32 scale;
  s32 radius;
  s32 sx;
  s32 oy;
  s32 ox;
  s32 d;

  (void)unusedFrameSlot;
  count = D_80146254;
  i = 0;
  if (count > 0) {
    fx = x << 16;
    fy = y << 16;
    limit = count;
    offset = 0;
    do {
      if (partyWorkRecordTable[offset] != 0) {
        scale = workRecordScaleState[offset];
        sx = *(s32 *)(scaledPositionXState + offset) * scale;
        /* Both products consume the same scale byte. Its value is dead after
         * the second multiply, so keep that product in the same local. */
        scale = *(s32 *)(scaledPositionYState + offset) * scale;
        oy = *(s32 *)(sharedPositionYState + offset);
        ox = *(s32 *)(sharedPositionXState + offset);
        radius = (recordRadiusTable[offset] + 2) << 15;
        d = ox + sx - fx;
        if (d < 0) {
          d = -d;
        }
        if (d < radius) {
          d = oy + scale - fy;
          if (d < 0) {
            d = -d;
          }
          if (d < radius) {
            return i;
          }
        }
      }
      i++;
      offset += 0x140;
    } while (i < limit);
  }
  return -1;
}
