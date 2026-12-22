#include "bof3/bof3.h"

/* Shared frame counter at 0x80143E6C, the phase source of the per-column sine
 * differences this step applies to the cell grid. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared focus coordinate halfwords: column at 0x8014930A and row at
 * 0x8014930E, the centre of the cell window this step updates. */
extern s16 renderCellXState; /* @source 0x8014930A @kind data */
extern s16 renderCellYState; /* @source 0x8014930E @kind data */

/* Shared channel halfword set to 1500 at entry. */
extern s16 D_8014932C; /* @source 0x8014932C @kind data */

/* Shared mode byte published as 2 on exit. */
extern u8 D_80149333; /* @source 0x80149333 @kind data */

/* Shared work-record coordinate pair 0x80147A8C/0x80147A90 and the distance
 * halfword 0x80147A96 this step refreshes through sampleMapHeight. */
extern s32 D_80147A8C; /* @source 0x80147A8C @kind data */
extern s32 D_80147A90; /* @source 0x80147A90 @kind data */
extern u16 workDistanceState; /* @source 0x80147A96 @kind data */

/* Task-record word cleared on exit. */
extern s32 D_80147A6C; /* @source 0x80147A6C @kind data */

/* Shared 12-bit-phase fixed-point sine helper of the main executable. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Shared fixed-point distance helper of the main executable. */
extern s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */

/* @source 0x801F2C04
 * @behavior Overlay grid-wave step over the shared map cell array. It sets
 *           the shared channel halfword 0x8014932C to 1500 and walks a
 *           35-by-35 window whose column base is the shared focus halfword
 *           0x8014930A minus 20 and whose row base is the shared focus halfword
 *           0x8014930E minus 20. For each window column it evaluates the shared
 *           12-bit-phase sine helper mathSineFixed at the frame counter
 *           0x80143E6C phase for that column and for the next column, each
 *           against the previous frame, shifts both answers down ten and keeps
 *           the two signed differences. For each window row whose column and
 *           row stay inside the shared width byte 0x80104000 and height byte
 *           0x80104001, it adds the current column difference to byte lanes +0
 *           and +2 and the next column difference to byte lanes +1 and +3 of
 *           the 4-byte cell at 0x80104030 indexed by row times width plus
 *           column. After the grid walk it stores the shared distance helper
 *           sampleMapHeight answer for the work-record coordinate pair
 *           0x80147A8C/0x80147A90 into the halfword 0x80147A96, clears the
 *           task-record word 0x80147A6C and publishes 2 at the shared byte
 *           0x80149333. Takes no arguments and returns nothing; its 0x38-byte
 *           frame saves $ra, $fp and $s0 through $s7.
 *
 *           Written directly from the original bytes with no sibling seed: the
 *           frame keeps the two focus bases and the two strength-reduced
 *           column phase steps, each grid cell uses 4-byte indexing with the
 *           row product added before the column word and the fixed 0x80104030
 *           byte bases, and the shared width byte 0x80104000 is re-read from
 *           its fixed address for every cell lane update so the byte stores
 *           between them force the original reloads. The 656-byte span opens
 *           on its own stack prologue and closes on jr $ra inside the declared
 *           boundary; the target data-candidates report lists no candidate and
 *           a payload scan of all 396 out/binaries/emi payloads found no
 *           byte-identical twin, so the data, carve and clone levers were
 *           declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyFocusCellWave(void) {
  s32 i;
  s32 j;
  s32 colBase;
  s32 rowBase;
  s32 delta0;
  s32 delta1;
  s32 col;
  s32 row;

  D_8014932C = 0x5DC;
  colBase = renderCellXState - 0x14;
  rowBase = renderCellYState - 0x14;
  for (i = 0; i < 0x23; i++) {
    delta0 =
        (mathSineFixed(((D_80143E6C << 7) + i * 0x180) & 0xFFF) >> 10) -
        (mathSineFixed((((D_80143E6C - 1) << 7) + i * 0x180) & 0xFFF) >> 10);
    delta1 =
        (mathSineFixed(((D_80143E6C << 7) + (i + 1) * 0x180) & 0xFFF) >> 10) -
        (mathSineFixed((((D_80143E6C - 1) << 7) + (i + 1) * 0x180) & 0xFFF)
         >> 10);
    col = colBase + i;
    for (j = 0; j < 0x23; j++) {
      row = rowBase + j;
      if (row >= 0 && row < PSX_PTR(u8, 0x80104001u)[0] && col >= 0 &&
          col < PSX_PTR(u8, 0x80104000u)[0]) {
        *(u8*)(0x80104030u + (row * PSX_PTR(u8, 0x80104000u)[0]) * 4u +
               col * 4u) += (u8)delta0;
        *(u8*)(0x80104032u + (row * PSX_PTR(u8, 0x80104000u)[0]) * 4u +
               col * 4u) += (u8)delta0;
        *(u8*)(0x80104031u + (row * PSX_PTR(u8, 0x80104000u)[0]) * 4u +
               col * 4u) += (u8)delta1;
        *(u8*)(0x80104033u + (row * PSX_PTR(u8, 0x80104000u)[0]) * 4u +
               col * 4u) += (u8)delta1;
      }
    }
  }
  workDistanceState = sampleMapHeight(D_80147A8C, D_80147A90);
  D_80147A6C = 0;
  D_80149333 = 2;
}
