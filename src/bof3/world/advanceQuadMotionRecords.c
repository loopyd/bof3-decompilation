#include "bof3/bof3.h"

/* Shared source-quad cursor cell of the main executable. The overlay's init
 * step 0x801F321C copies the 55 quads it points at into the local table at
 * 0x800E4FA8 and recentres their corners around each quad average, while this
 * integrator keeps reading the same cursor to hand the original quads to the
 * projector. The cell is outside this overlay's image and is bound by this
 * target's generated symbol map. */
extern u8* D_80147B40; /* @source 0x80147B40 @kind data */

/* This target's quad-corner projector, the flushed lift of 0x801F3588. */
void projectQuadCorners(void* target, void* source, void* motion);

/* @source 0x801F34B8
 * @behavior Overlay motion integrator called with no arguments by the
 *           state-step 0x801F2CC8. It walks the 55 0x28-byte quad records of
 *           this payload: the target quad table at 0x800E4FA8, the source quad
 *           cursor published at 0x80147B40, and the 0x18-byte motion-record
 *           table at 0x800E4A80. For every record it increments the signed
 *           z-velocity halfword +0x0C by one, adds the velocity halfwords
 *           +0x08, +0x0A and +0x0C into the position halfwords +0x00, +0x02
 *           and +0x04 (the z add uses the just-incremented +0x0C), and hands
 *           the current target quad, source quad and motion record to this
 *           target's projector 0x801F3588. All three cursors advance by one
 *           0x28-byte quad or one 0x18-byte motion record per iteration, and
 *           the walk is bottom-tested against a byte-width counter below 0x37.
 *           Takes no arguments, returns nothing and keeps the 0x28-byte frame
 *           holding $s0 to $s3 and $s4 plus $ra at 0x24.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * First-seed shape: written directly from the original bytes with the statement
 * order of the shape sibling integrateMotionTable at 0x801F362C in
 * emi/world00/area024/14, which walks a 27-entry motion table with this same
 * per-record update form; the saved-register assignment came from that
 * sibling's source-first pointer declaration order.
 */
void advanceQuadMotionRecords(void) {
  u8*  source = D_80147B40;
  u8*  target = PSX_PTR(u8, 0x800E4FA8u);
  u16* record = PSX_PTR(u16, 0x800E4A80u);
  u8   i = 0u;
  do {
    record[6] = (u16)(record[6] + 1);
    record[0] = (u16)(record[0] + record[4]);
    record[1] = (u16)(record[1] + record[5]);
    record[2] = (u16)(record[2] + record[6]);
    projectQuadCorners(target, source, record);
    target += 0x28;
    source += 0x28;
    record += 0xC;
    i += 1u;
  } while (i < 0x37u);
}
