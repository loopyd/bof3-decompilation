#include "bof3/bof3.h"

/* Work-object pointer cell in scratchpad: the battle code publishes this
 * overlay work record here and every access in this overlay reaches it through
 * this cell. The original re-reads the cell for the decrement arm, for the
 * threshold halving after the call and for the final advance test. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's colour table at 0x800C2640: three byte lanes selected by the
 * current enemy work record byte 0xF0 minus eight, times three. */
extern u8 stateStepDataTable[]; /* @source 0x800C2640 @kind data */
extern u8 D_800C2641[]; /* @source 0x800C2641 @kind data */
extern u8 D_800C2642[]; /* @source 0x800C2642 @kind data */

/* Shared main-executable coloured tile primitive emitter at 0x801D9DBC: it
 * emits one semi-transparent tile at the current primitive cursor from the
 * packed 15-bit colour and the tile row selected by arg2. */
extern void drawColorTilePrim(s16 arg0, s16 arg1, s32 arg2, s32 arg3,
                              u8 arg4); /* @source 0x801D9DBC */

/* @source 0x800C19C0
 * @behavior Entry 1 of the nine-word handler run based at 0x800C26B0, which
 * callWorkStateStep indexes with the work record dispatch byte at +4. On each
 * frame it loads the work record published at the scratchpad pointer cell
 * 0x1F800044: while its byte +9 differs from the threshold byte +0x0A it
 * decrements byte +9 by one, and once the two meet it packs the colour entry
 * the current enemy work record byte 0xF0 minus eight selects from the three
 * byte lanes at 0x800C2640, 0x800C2641 and 0x800C2642 (each lane shifted right
 * three, then placed at bits 10, 5 and 0), emits one semi-transparent tile with
 * drawColorTilePrim(0, 0, 0xB, colour, 1), and halves byte +0x0A. After that
 * common path it reloads the pointer cell and, when byte +9 is zero, increments
 * work byte +4 to hand the record to entry 2 at 0x800C1AB4. Takes no arguments
 * and returns nothing; the 0x20-byte frame keeps $ra at 0x18 across the one
 * call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void shrinkScaleHalveThreshold(
    void) {
  u8 *enemy;
  s32 index;
  u32 red;
  u32 green;
  u32 blue;

  if (D_1F800044[9] == D_1F800044[0x0A]) {
    enemy = battleCurrentEnemyWork;
    index = (enemy[0xF0] - 8) * 3;
    red = (u32)stateStepDataTable[index] >> 3;
    green = (u32)D_800C2641[index] >> 3;
    blue = (u32)D_800C2642[index] >> 3;
    drawColorTilePrim(0, 0, 0x0B, blue | ((red << 10) + (green << 5)), 1);
    D_1F800044[0x0A] >>= 1;
  } else {
    D_1F800044[9]--;
  }
  if (D_1F800044[9] == 0) {
    D_1F800044[4]++;
  }
}
