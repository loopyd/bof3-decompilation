#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell published by the front end. The entry
 * and post-call group reads use the named cell; the window reload point uses
 * the fixed-address slot accessor so it materialises a folded lui/lw pair
 * after the intervening record stores.
 * @source 0x1F800044 @kind bss
 */
extern u8* scratchpadWorkPointer;

/* Per-index seed tables of this overlay's data blob at 0x801F3F5C. The byte
 * pairs at 0x801F3F7C and 0x801F3F7D are indexed by twice the record halfword
 * at offset 0x36 and replace that halfword and the one at 0x3A. The halfword
 * table at 0x801F3F70 supplies both the depth subtraction and the record
 * halfword at 0x32, and the byte at 0x801F3F78 is stored shifted into the
 * record word at 0x0C.
 * @source 0x801F3F70 @kind data
 */
extern u16 D_801F3F70[];
/* @source 0x801F3F78 @kind data */
extern u8 D_801F3F78[];
/* @source 0x801F3F7C @kind data */
extern u8 D_801F3F7C[];
/* @source 0x801F3F7D @kind data */
extern u8 D_801F3F7D[];

/* Shared camera coordinate words of the main executable. Both lie outside
 * this overlay's payload; the generated undefined-syms map binds them.
 * @source 0x80145EC4 @kind data
 */
extern s32 sharedPositionXState; /* @source 0x80145EC4 */
/* @source 0x80145EC8 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 */

/* Resident distance helper of the main executable: takes the two coordinate
 * words of a work record and returns their signed distance as a halfword. */
/* @source 0x8015477C @kind unknown */
extern s16 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* Overlay draw routine at 0x801F3070, lifted in this target. */
void renderRouteQuads(s32 arg0);

/* @source 0x801F2CA0
 * @behavior Entry 0 of the five-word handler run based at 0x801F3F5C, whose
 *           other words are 0x801F2E1C, 0x801F2F00, 0x801F2F5C and 0x801F3000,
 *           and which the overlay dispatcher at 0x801F2C5C indexes by the work
 *           record state byte at offset 0x02. Seeds the record published at the
 *           scratchpad pointer cell 0x1F800044 from this overlay's per-index
 *           tables: the byte at 0x801F3F7C indexed by twice the signed halfword
 *           at offset 0x36 replaces that halfword, the byte at 0x801F3F7D at
 *           that index replaces the halfword at offset 0x3A, half the negation
 *           of the signed distance sampleMapHeight returns for the record words at
 *           0x34 and 0x38 less the halfword at 0x801F3F70 indexed by the original
 *           0x36 halfword lands at 0x3E, and that table halfword also lands at
 *           0x32. Clears the halfword at 0x30, increments the state byte at
 *           0x02, stores the byte at 0x801F3F78 indexed by the original 0x36
 *           halfword shifted left 24 bits into the word at 0x0C, and then tests
 *           the camera window: when sharedPositionXState lies no further than 0x8000 from
 *           (((halfword 0x36 + 1) << 16) | 0x8000) and sharedPositionYState lies no
 *           further than 0x10000 from halfword 0x3A's own cell start or its next
 *           cell start, it stores 0xC0 at 0x30 and 3 at 0x02. Every path finishes
 *           with renderRouteQuads called with mode 1. Takes no arguments and
 *           returns nothing; the 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14
 *           and $s0 at 0x10 across the distance call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPoseDraw(void) {
  s32 index;
  s32 dist;
  s32 cur;
  u8* work;
  u8* gate;
  u8 seed;

  index = FIELD_REF(s16, scratchpadWorkPointer, 0x36);
  FIELD_REF(u16, scratchpadWorkPointer, 0x36) = D_801F3F7C[index * 2];
  FIELD_REF(u16, scratchpadWorkPointer, 0x3A) = D_801F3F7D[index * 2];
  dist = sampleMapHeight(FIELD_REF(s32, scratchpadWorkPointer, 0x34),
                       FIELD_REF(s32, scratchpadWorkPointer, 0x38));
  work = scratchpadWorkPointer;
  FIELD_REF(s16, work, 0x3E) = -dist / 2 - D_801F3F70[index];
  FIELD_REF(u16, work, 0x32) = D_801F3F70[index];
  seed = D_801F3F78[index];
  FIELD_REF(u8, work, 0x02) = FIELD_REF(u8, work, 0x02) + 1;
  FIELD_REF(u16, work, 0x30) = 0;
  gate = SPAD_PTR_SLOT(u8, 0x44u);
  FIELD_REF(u32, work, 0x0C) = (u32)seed << 24;

  cur = FIELD_REF(s16, gate, 0x36);
  {
    s32 diff;

    diff = sharedPositionXState - (((cur + 1) << 16) | 0x8000);
    diff = __builtin_abs(diff);
    if (diff > 0x8000) {
      goto draw;
    }
  }
  {
    s32 row;
    s32 diff;

    row = FIELD_REF(s16, gate, 0x3A);
    diff = sharedPositionYState - (row << 16);
    diff = __builtin_abs(diff);
    if (diff > 0x10000) {
      diff = sharedPositionYState - ((row + 1) << 16);
      diff = __builtin_abs(diff);
      if (diff > 0x10000) {
        goto draw;
      }
    }
  }
  FIELD_REF(u16, gate, 0x30) = 0xC0;
  FIELD_REF(u8, gate, 0x02) = 3;

draw:
  renderRouteQuads(1);
}
