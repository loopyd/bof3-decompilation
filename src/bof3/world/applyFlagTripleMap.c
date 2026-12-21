#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. The original re-materialises the cell
 * address and reloads the pointer at each access group, because the store
 * through the loaded pointer may alias the cell itself. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Resident map cell base pointer word of the main executable, reloaded on
 * every inner iteration after the cell store. */
extern u32 stampMapBase; /* @source 0x8014931C @kind unknown */

/* Shared overlay state byte of the main executable, written with the final
 * table byte. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* This overlay's own data blob at 0x801F2E90: the three packed flag cells sit
 * at its head, followed by the halfword table at 0x801F2E92 and the state code
 * table at 0x801F2E9F. Both are interior addresses of the reviewed textbin
 * run, so their D_<ADDRESS> names bind without target-map rows. */
extern u16 D_801F2E92[]; /* @source 0x801F2E92 @kind data */
extern u8 D_801F2E9F[]; /* @source 0x801F2E9F @kind data */

/* Packs the three flag cells at 0x801F2E90 into a one-based offset code; it is
 * a later code span of this same overlay. */
extern u32 packFlagTripleOffset(void); /* @source 0x801F2D04 @kind function */

/* @source 0x801F2C04
 * @behavior Applies the packed flag-triple offset to this overlay's map
 *           state. Reads the work record published at the scratchpad pointer
 *           cell 0x1F800044 and its unsigned byte 2, calls 0x801F2D04 to pack
 *           the three flag cells at 0x801F2E90, and skips the update when the
 *           stored byte already equals the packed value. Otherwise it stores
 *           the packed value into work byte 2, reads the unsigned halfword of
 *           0x801F2E92 indexed by that byte, writes it into work halfword 0x3E,
 *           picks fill 0x10 unless that halfword sign-extended is -0x80 (then
 *           0), and stores the fill into the map cells of rows 3 through 6 and
 *           columns 0x42 through 0x44 of the cell array based at the resident
 *           map pointer word 0x8014931C with row stride byte 0x80104000,
 *           reloading the stride byte address once and reading both the stride
 *           byte and the base word on every inner iteration. It then loads
 *           0x801F2E9F indexed by work byte 2 and stores it in the shared state
 *           byte 0x8014933B; that last load sits in the return register and the
 *           epilogue leaves it there. Declared void; takes no arguments.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyFlagTripleMap(void) {
  u8 current;
  s32 row;
  s32 col;
  u16 offset;
  u8 fill;

  current = D_1F800044[2];
  if (current != packFlagTripleOffset()) {
    D_1F800044[2] = (u8)packFlagTripleOffset();
    offset = D_801F2E92[D_1F800044[2]];
    FIELD_REF(u16, D_1F800044, 0x3Eu) = offset;
    fill = ((s16)offset != -0x80) ? 0x10 : 0;
    for (row = 3; row < 7; row++) {
      for (col = 0x42; col < 0x45; col++) {
        *(u8*)(stampMapBase + row * PSX_PTR(u8, 0x80104000u)[0] + col) = fill;
      }
    }
  }
  overlayDrawMode = D_801F2E9F[D_1F800044[2]];
}
