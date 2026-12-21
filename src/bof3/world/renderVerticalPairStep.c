#include "bof3/bof3.h"

/* Pointer cell of the work record this overlay publishes and every record
 * handler of the target reads, the record the pair points below live in.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Shared distance query of the main executable: it answers the 16.16 distance
 * between the two point words this overlay hands it. */
extern s32 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */

/* Shared main-RAM flag bank, outside this overlay's payload. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Shared flag tester and sound-cue dispatcher of the main executable, both
 * outside this overlay's payload; Splat binds them by their raw names. */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */

/* Probe-run seeding of this payload, left an `asm` span of this target. */
void probeAxisFoundOctant(u8 axis);

/* Pair connector of this payload, reached twice per loop iteration from this
 * body: it takes the two three-word points at +0x0C and +0x18 of the work
 * record. */
void renderLineQuadsBetween(u8* point0, u8* point1);

/* Empty local routine at 0x801F3A7C, reached here with the same two point
 * addresses; its own body reads no argument. */
void noopHandler();

/* @source 0x801F2CE0
 * @behavior Step handler 1 of the local four-entry step table based at
 *           0x801F4430, the table the dispatcher at 0x801F2C04 indexes by the
 *           work record byte at +0x01. Clears the record's shade index at +0x06
 *           and, after a fresh read of the scratchpad pointer cell 0x1F800044,
 *           fixes both of the record's three-word points on the shared x word
 *           0x5C0000 (point 0 at +0x0C, point 1 at +0x18) and seeds point 0's
 *           y word at +0x10 with 0x98000. It then stores the 16.16 distance of
 *           the point 0 x word and the midpoint of point 1's y word and
 *           0x98000 into the record halfword +0x3E and seeds the octant probe
 *           with mode 0, the x-fixed run at 0x5C0000. Each of its two loop
 *           passes reads the record cell again, advances point 1's y word by
 *           0x20000, copies point 0's x word into the draw pair word +0x34,
 *           sets both z words +0x14 and +0x20 to the record halfword +0x3E
 *           plus 0x100 (then plus 0x200 on the second pass), sets the draw
 *           pair word +0x38 to the midpoint of point 0's and point 1's y
 *           words, and hands both point addresses to the connector at
 *           0x801F3288 twice per pass, then to the empty routine 0x801F3A7C.
 *           After the loop it advances point 0's y word to the unstepped point
 *           1 y word and point 1's y word by 0x20000. When flag 0x5C of the
 *           main-RAM flag bank 0x80144F28 is set it queues sound cue 0x206 and
 *           selects step handler 3 at 0x801F2FF0 through the record step byte
 *           at +0x01. Takes no arguments and returns nothing; its 0x20-byte
 *           frame keeps $ra at 0x18 and $s1/$s0 at 0x14/0x10.
 *
 *           Shape evidence: a little-endian word compare of this 0x188-byte
 *           span against this payload's sibling at 0x801F2E68 shows one body
 *           with the axes swapped (the fixed coordinate, the shared word and
 *           the probe mode differ), and no other payload under out/binaries
 *           carries this body, so the seed was written directly from these
 *           bytes in the statement order of the exact World03/Area139/13
 *           handlers that use the same scratchpad record. The range opens on
 *           its own 0x20-byte frame and closes on its own jr $ra inside the
 *           declared boundary, so the data, carve and clone levers are
 *           ineligible, and m2c was not needed.
 *           Representation notes: the first seed kept one work pointer local
 *           for the whole body and measured 46/98 instructions with a frame of
 *           0x28; reading the scratchpad pointer cell at each use through the
 *           pointer cell symbol instead of one long-lived local measured 81/98,
 *           and splitting the z-word temporary of the second pass out of the
 *           loop-pass temporary (the block-scoped temp spelling) measured
 *           98/98, because one shared temporary pinned that value to a register
 *           shared with the first pass and the scheduler then hoisted it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderVerticalPairStep(void) {
  u8 i;

  D_1F800044[6] = 0;
  FIELD_REF(s32, D_1F800044, 0xCu) = 0x5C0000;
  FIELD_REF(s32, D_1F800044, 0x18u) = 0x5C0000;
  FIELD_REF(s32, D_1F800044, 0x10u) = 0x98000;
  FIELD_REF(s16, D_1F800044, 0x3Eu) = sampleMapHeight(
      FIELD_REF(s32, D_1F800044, 0xCu),
      (FIELD_REF(s32, D_1F800044, 0x1Cu) + 0x98000) / 2);
  probeAxisFoundOctant(0);

  i = 0;
  do {
    s32 value;

    FIELD_REF(s32, D_1F800044, 0x1Cu) =
        FIELD_REF(s32, D_1F800044, 0x10u) + 0x20000;
    FIELD_REF(s32, D_1F800044, 0x34u) = FIELD_REF(s32, D_1F800044, 0xCu);
    value = (FIELD_REF(s16, D_1F800044, 0x3Eu) + 0x100) << 16;
    FIELD_REF(s32, D_1F800044, 0x20u) = value;
    FIELD_REF(s32, D_1F800044, 0x14u) = value;
    FIELD_REF(s32, D_1F800044, 0x38u) = (FIELD_REF(s32, D_1F800044, 0x10u) +
        FIELD_REF(s32, D_1F800044, 0x1Cu)) / 2;
    renderLineQuadsBetween(D_1F800044 + 0xC, D_1F800044 + 0x18);

    {
      s32 z;

      z = (FIELD_REF(s16, D_1F800044, 0x3Eu) + 0x200) << 16;
      FIELD_REF(s32, D_1F800044, 0x20u) = z;
      FIELD_REF(s32, D_1F800044, 0x14u) = z;
    }
    renderLineQuadsBetween(D_1F800044 + 0xC, D_1F800044 + 0x18);

    noopHandler(D_1F800044 + 0xC, D_1F800044 + 0x18);

    FIELD_REF(s32, D_1F800044, 0x10u) = FIELD_REF(s32, D_1F800044, 0x1Cu);
    FIELD_REF(s32, D_1F800044, 0x1Cu) =
        FIELD_REF(s32, D_1F800044, 0x1Cu) + 0x20000;
    i++;
  } while (i < 2);

  if (testSharedFlagBit((u32)&exeFlagBank, 0x5C) != 0) {
    queueFrontendCue(0x206);
    D_1F800044[1] = 3;
  }
}
