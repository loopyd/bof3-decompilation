#include "bof3/bof3.h"

/* Scratchpad pointer cell at 0x1F800044 publishing the overlay work object
 * this handler reads and writes.
 * @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkPointer;

/* Shared main-RAM words this handler adds as the point base. The overlay has
 * no writer of them; they belong to the shared front-end state maintained
 * outside this payload, and the original reloads all three after the work
 * object stores, so they are declared volatile.
 * @source 0x80147B24 @kind data */
extern volatile s32 D_80147B24;
/* @source 0x80147B28 @kind data */
extern volatile s32 basePointYState;
/* @source 0x80147B2C @kind data */
extern volatile s32 D_80147B2C;

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void queueFrontendCue(u16 arg0);
void renderTintedLineBetween(const void* arg0, const void* arg1, u8 arg2);

/* @source 0x801F7C24
 * @behavior Overlay per-frame work handler and entry 9 (the pointer word at
 * 0x801FD19C) of the sixteen-word code-pointer run based at 0x801FD178 that
 * dispatchWorkStateHandler (0x801F7174) selects with the work object's
 * unsigned byte at offset 0x01 scaled by four, and entry 1 of the eight-word
 * run based at 0x801FD198 that dispatchWorkStateHandler2 (0x801F7BA8) selects
 * with the same byte: it is reached while that byte reads 9 in the first run
 * and 1 in the second. It builds two three-word points in the scratchpad work
 * object published at 0x1F800044: the shared main-RAM triple D_80147B24,
 * basePointYState, D_80147B2C supplies the base coordinates, and each endpoint adds
 * a rotated offset sampled from the work object's word at 0x6C through
 * mathCosineFixed (cosine) and mathSineFixed (sine), the x offset reading
 * (base.vx * cosine - base.vy * sine) >> 12 and the y offset reading
 * (base.vx * sine + base.vy * cosine) >> 12 with local base words -0x6000,
 * 0xFFFEE000 and 0x01000000, the z word copied unchanged. The first point is
 * stored at work words +0x34, +0x38 and +0x3C, the second at +0x0C, +0x10 and
 * +0x14 with the signed halfword at work +0x2E shifted left by 15 subtracted
 * from its x word, and renderTintedLineBetween (0x801F7E34) draws the line
 * between the two points with tint 0x40. It then increments the work halfword
 * at +0x2E, and when the incremented signed halfword reads 0x14A it queues
 * front-end cue 0x216 through queueFrontendCue and increments the work object's
 * dispatch byte at offset 0x01, advancing the overlay to the next handler. It
 * takes no arguments, returns nothing, and its 0x38-byte frame holds two
 * 16-byte VECTOR locals (the base triple at +0x10 and the computed offset at
 * +0x20) plus the saved $s0 at +0x30 and $ra at +0x34.
 *
 * Representation: the original materializes the address of D_80147B24 once
 * in $a0 because both of its loads use that address, so that cell is read
 * through a local pointer; basePointYState and D_80147B2C keep their folded symbol
 * loads and reload after the work-object stores. All three shared cells are
 * read-only here and keep the volatile qualifier that reproduces those
 * reloads. The two 16-byte stack blocks at sp+0x10 and sp+0x20 are VECTOR
 * locals (the fixed base and the computed offset) whose unused pad words at
 * +0x1C and +0x2C the original never touches.
 *
 * Name evidence: the angle-sampled offsets name the angle, the single call to
 * renderTintedLineBetween names the line, and the work byte-1 increment after
 * the 0x14A counter names the advance. Levers: the data lever is ineligible
 * because the span opens on its own prologue, ends on jr $ra and holds no data
 * blob; the carve lever is ineligible because 0x801F7C24 is one declared row
 * ending at the next declared entry 0x801F7E14; the clone lever is declined
 * because a full payload scan of all 398 out/binaries files finds no
 * byte-identical copy of the 0x1F0-byte span.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAngleLineAdvance(void) {
  VECTOR base;
  VECTOR offset;
  u8* work;
  u16 count;
  volatile s32* px;

  base.vx = -0x6000;
  base.vy = 0xFFFEE000;
  base.vz = 0x01000000;
  offset.vx =
      (base.vx * mathCosineFixed(*(s32*)(scratchpadWorkPointer + 0x6C)) -
       base.vy * mathSineFixed(*(s32*)(scratchpadWorkPointer + 0x6C))) >> 12;
  offset.vy =
      (base.vx * mathSineFixed(*(s32*)(scratchpadWorkPointer + 0x6C)) +
       base.vy * mathCosineFixed(*(s32*)(scratchpadWorkPointer + 0x6C))) >> 12;
  offset.vz = base.vz;
  px = &D_80147B24;
  *(s32*)(scratchpadWorkPointer + 0x34) = *px + offset.vx;
  *(s32*)(scratchpadWorkPointer + 0x38) = basePointYState + offset.vy;
  *(s32*)(scratchpadWorkPointer + 0x3C) = D_80147B2C + offset.vz;
  *(s32*)(scratchpadWorkPointer + 0x0C) =
      (*px + offset.vx) - (*(s16*)(scratchpadWorkPointer + 0x2E) << 15);
  *(s32*)(scratchpadWorkPointer + 0x10) = basePointYState + offset.vy;
  *(s32*)(scratchpadWorkPointer + 0x14) = D_80147B2C + offset.vz;
  renderTintedLineBetween(scratchpadWorkPointer + 0x34,
                          scratchpadWorkPointer + 0x0C, 0x40);
  work = scratchpadWorkPointer;
  count = *(u16*)(work + 0x2E) + 1;
  *(u16*)(work + 0x2E) = count;
  if ((s16)count == 0x14A) {
    queueFrontendCue(0x216);
    work = scratchpadWorkPointer;
    work[1]++;
  }
}
