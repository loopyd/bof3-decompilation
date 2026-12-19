#include "bof3/bof3.h"

/* Scratchpad pointer cell publishing the overlay work record; the original
 * reloads it once for the opening field group, once for the sign check after
 * the motion word store and once more for the phase test. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Global pointer cell of the shared record whose halfword at +0x122 this
 * handler lowers by two on the non-zero phase path. */
extern u8* publishedWorkRecordState; /* @source 0x80146250 @kind unknown */

/* Shared sequence selector of the main executable; this body passes the
 * literal 0x51. */
u32 func_8014D8D4(u8 arg0);

/* @source 0x801F2FD4
 * @behavior Entry 1 of the work-byte-4 handler table at 0x801F49A0 that the
 * dispatcher at 0x801F2E58 reaches; entry 0 of that table is 0x801F2E9C, which
 * arms the phase byte at +0x0A and the motion words this body consumes. It
 * loads the work record published at the scratchpad pointer cell 0x1F800044
 * once for the opening group: reads the accumulator word at +0x34, the phase
 * byte at +0x0A, the word at +0x0C and the word at +0x10, adds the word at
 * +0x0C into the accumulator word at +0x34, decrements the phase byte at +0x0A,
 * adds the word at +0x10 into the word at +0x38, adds the signed word at +0x14
 * shifted right by 8 into the unsigned halfword at +0x3E, then saves the word
 * at +0x14, subtracts 0x700 from it and writes it back. When the saved word is
 * positive it reloads the pointer cell and the word at +0x14 and, if that value
 * is negative, requests the shared sequence 0x51 through func_8014D8D4.
 * Finally it reloads the cell and tests the phase byte at +0x0A: when zero it
 * clears the handler byte at +0x04 so the first table dispatches again,
 * otherwise it loads the shared record through pointer cell 0x80146250 and
 * lowers its unsigned halfword at +0x122 by 2. Takes no arguments and returns
 * nothing; the 0x18-byte frame keeps only the return address at 0x10 across the
 * single call.
 * @status partial
 * @match 90.57
 * @residual 48/53 instructions, 212 of 212 bytes; first difference at offset
 *           0x14 where the original loads the phase byte with lbu a2,0x0A(v1)
 *           before lw a0,0x0C(v1), while this body issues the 0x0C load at that
 *           slot; the residual is post-reload entry-block scheduling of the
 *           same instructions, not representation, statement order or a
 *           missing cell reload.
 */
void stepWorkMotionPhase(void) {
  u8* work;
  u8* shared;
  s32 x;
  s32 dx;
  s32 dy;
  u8 phase;
  s32 velocity;

  work = D_1F800044;
  x = *(s32*)(work + 0x34);
  phase = work[0x0A];
  dx = *(s32*)(work + 0x0C);
  dy = *(s32*)(work + 0x10);
  *(s32*)(work + 0x34) = x + dx;
  work[0x0A] = phase - 1;
  *(s32*)(work + 0x38) += dy;
  *(u16*)(work + 0x3E) += *(s32*)(work + 0x14) >> 8;
  velocity = *(s32*)(work + 0x14);
  *(s32*)(work + 0x14) = velocity - 0x700;
  if (velocity > 0) {
    if (*(s32*)(D_1F800044 + 0x14) < 0) {
      func_8014D8D4(0x51);
    }
  }
  if (D_1F800044[0x0A] == 0) {
    D_1F800044[0x04] = 0;
  } else {
    shared = publishedWorkRecordState;
    *(u16*)(shared + 0x122) -= 2;
  }
}
