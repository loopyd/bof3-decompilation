#include "bof3/bof3.h"
#include <rand.h>

/* Scratch work object published through the pointer cell at 0x1F800044. The
 * original materialises the cell as `lui 0x1F80` plus `lw 0x44(reg)` once,
 * before the two rand() calls, and keeps that pointer in $s3 for both
 * coordinate halves, so the named cell symbol is the binding. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared angular helpers: mathCosineFixed and mathSineFixed return the
 * 12-bit-scaled sine and cosine of a column angle handed in as $a0. */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* @source 0x801F3D54
 * @behavior Seeds one 0xE-byte work record - the record kind the overlay's own
 *           ticker
 *           tickRearmExpiredCountdowns
 *           walks in the table at 0x800E4800 and hands to
 *           renderClampedVerticalBar as a flat
 *           vertical bar. It draws a random column angle from `rand() & 0xFC0`
 *           and a random reach from `rand() & 0x38`, then stores, all as
 *           halfwords: the record's +0x0 x takes the scratch work object's
 *           halfword +0xC plus (cosine(angle) * reach) >> 12; its +0x2 y takes
 *           the work halfword +0xE plus (sine(angle) * reach) >> 13 and that
 *           same value is copied to the +0xA clamp; +0x4 half-height, +0x6
 *           velocity and +0x8 minimum clamp take zero; and +0xC takes 0x20, the
 *           countdown the ticker decrements before re-arming through this
 *           helper. The scratch work object is the one published at
 *           0x1F800044, read once into $s3 before the rand() calls. Caller
 *           evidence: the overlay's phase handler advanceCounterSequenceCue calls it at
 *           0x801F2FEC only with a record returned by
 *           queryFreeRecordCountdown,
 *           and the ticker calls it at 0x801F3A60 on the table entry whose +0xC
 *           countdown just reached zero (that ticker decrements +0xC by one,
 *           steps +0x2 down by +0x6, grows +0x4 and adds `countdown & 1` to
 *           +0x6 per frame), so the helper fills a claimed but uninitialised
 *           record. The 0xE-byte stride, the +0xC free marker and the 0x80-entry
 *           table come from the exact siblings clearWorkRecordCountdownsAt800E4800-
 *           World01Area06714_801F39AC and
 *           queryFreeRecordCountdown;
 *           the +0x0/+0x2/+0x4/+0x8/+0xA bar geometry comes from the sibling
 *           renderClampedVerticalBar. This
 *           helper takes the record in $a0, returns nothing and reads no other
 *           state; the 0x28-byte frame saves $ra and $s0-$s3 for the angle, the
 *           reach, the record pointer and the work pointer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRandomAroundObject(
    u8* record) {
  u8* work;
  u16 angle;
  s32 y;
  s32 reach;

  work = scratchpadWorkPointer;
  angle = rand() & 0xFC0;
  reach = rand();
  reach &= 0x38;
  FIELD_REF(u16, record, 0x0u) =
      FIELD_REF(u16, work, 0xCu) + ((reach * mathCosineFixed(angle)) >> 12);
  y = FIELD_REF(u16, work, 0xEu) + ((reach * mathSineFixed(angle)) >> 13);
  FIELD_REF(u16, record, 0x8u) = 0;
  FIELD_REF(u16, record, 0x4u) = 0;
  FIELD_REF(u16, record, 0x6u) = 0;
  FIELD_REF(u16, record, 0x2u) = y;
  FIELD_REF(u16, record, 0xAu) = y;
  FIELD_REF(u16, record, 0xCu) = 0x20;
}
