#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell, bound by its own D_ name and not by
 * SPAD_PTR_SLOT: this body materializes the base itself for each of its three
 * accesses (lui $v0,0x1F80 / lw $v0,68($v0), then again through $a1 and through
 * $v1), while the macro's absolute-constant lvalue makes the compiler hold
 * 0x1F800044 in a callee-saved register and load through offset zero. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared battle flag halfword in main RAM, outside this overlay's image. This
 * target's generated undefined_syms_auto.txt carried the address while this
 * span was asm, and the extern carries its own source tag; no target-map row
 * is added here. */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* Shared main-program readiness helper; its result is dropped here. */
extern void stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* Shared main-program rectangle clear, carried by the main executable as
 * clearRenderRect(x, y, width, height). */
extern void clearRenderRect(s16 x, s16 y, s16 w, s16 h); /* @source 0x8014E564 */

/* Main-executable helper at 0x8015D71C, invoked here with selector 0x601; its
 * role is not established and this declaration carries no return value. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* This payload's sprite render helper, defined in renderRecordSprite.c. */
extern void renderRecordSprite(u16 arg0); /* @source 0x800C1C08 */

/* @source 0x800C1978
 * @behavior Entry 1 of this payload's byte-3 handler run based at 0x800C1EBC:
 *   it raises bit 0x400 of the shared main-program halfword battleFlagsState through
 *   one register-held address, calls the shared readiness helper stepActiveWorkSequence
 *   with its result dropped, clears the 0x80-by-0x100 rectangle at (0x340,
 *   0x100) through clearRenderRect and sends selector 0x601 to requestResourceSelector. It
 *   then seeds the scratchpad work record published through the pointer cell
 *   0x1F800044: it saves the staged anchor halfwords at 0x2E and 0x30 into the
 *   record words at 0x18 and 0x1C, writes 0x32 and 0x41 into those staged
 *   anchors, clears record word 0x20, raises bits 0x8 and 0x80 of record byte
 *   0x24, re-reads the pointer cell and passes the record's unsigned halfword at
 *   0x20 to the sprite render helper at 0x800C1C08. Finally it re-reads the cell
 *   once more and writes 2 into record byte 3, the byte the byte-3 dispatcher
 *   callTertiaryHandler indexes its own run with, so the next step is entry 2,
 *   renderCounterPairStep at 0x800C1A24. The 0x18-byte frame only keeps $ra at
 *   0x10 across the calls. No word of this payload holds this function's
 *   address and no jal reaches it: its address is the word 0x800C1978 at
 *   0x800C1EC0, entry 1 of the byte-3 handler run, so the run is its caller and
 *   its argument roles stay structural. The function returns nothing and writes
 *   no other state.
 * @status partial
 * @match 86.05
 * @residual Six instructions of the work-record seeding block remain a
 *   scheduling and register-allocation residual: the original keeps the flags
 *   load in $v1 and places the staged 0x30 halfword load (lh a0,48(v0)) before
 *   the word 0x20 clear and the byte 0x24 OR store, while this build emits the
 *   flags byte in $a0, the 0x32 constant in $v1 and schedules lh a0,48(v0)
 *   after the byte 0x24 store; the first mismatch is index 20, original
 *   lbu v1,36(v0) against build lbu a0,36(v0), with 37 of 43 instructions
 *   matching at the original 172 bytes.
 *
 * Measurement notes: clean-C probes were measured through the shape sweeper.
 * Statement orders, swapped anchor-load order, declared anchor widths (s16,
 * u32), unsigned constants and casts, pointer-index and struct-record views,
 * split mask locals, block scopes, single-use scopes, local constant copies,
 * three pointer-cell locals, inline anchor stores and alternate cell spellings
 * all returned the same 37/43 instruction class at 172 bytes or regressed.
 */
void stateInitRecordSprite(void) {
  u16 *flags;
  u8 *work;
  u8 *record;
  s32 anchorX;
  s32 anchorY;

  flags = (u16 *)&battleFlagsState;
  *flags |= 0x400;
  stepActiveWorkSequence();
  clearRenderRect(0x340, 0x100, 0x80, 0x100);
  requestResourceSelector(0x601);
  work = D_1F800044;
  anchorX = *(s16 *)(work + 0x2E);
  *(s16 *)(work + 0x2E) = 0x32;
  anchorY = *(s16 *)(work + 0x30);
  *(u32 *)(work + 0x20) = 0;
  work[0x24] |= 0x88;
  record = D_1F800044;
  *(s16 *)(work + 0x30) = 0x41;
  *(u32 *)(work + 0x18) = anchorX;
  *(u32 *)(work + 0x1C) = anchorY;
  renderRecordSprite(*(u16 *)(record + 0x20));
  D_1F800044[3] = 2;
}
