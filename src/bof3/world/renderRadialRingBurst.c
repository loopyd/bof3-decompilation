#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell. */
/* @source 0x1F800044 @kind data */
extern u8* scratchpadWorkPointer;

/* @source 0x8017B2B4 */
extern s32 GetGraphType(void);

void appendRenderPrim(u32 ot_index, u32 primitive_size);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

extern void renderRadialSixtyBlack(s32 x, s32 y, s32 radius, s32 shade);
void renderRadialRingBand(s32 x, s32 y, s32 radius, s32 shade);

/* @source 0x801F36DC
 * @behavior Overlay radial ring burst drawer: takes no arguments and returns
 *           no value. It selects draw-mode texture page 0x2A5 when the shared
 *           graph type reads 1 or 2 and 0xB5 otherwise, arms the shared
 *           primitive cursor through SetDrawMode and queues the 0xC-byte draw
 *           mode packet at ordering table index 4. It then advances the work
 *           byte at offset 9 of the scratchpad work record at 0x1F800044 by one
 *           unless that byte is 0xFF. From that byte it derives the radius
 *           0x20 + max(byte - 0x14, 0) * 20 capped at 0x1F4 and the disc shade
 *           0x80 + max(byte - 0x14, 0) * 12 capped at 0xFF and calls the radial
 *           fade disc renderer at 0x801F3EA0 with centre (0x82, byte + 10).
 *           It then draws four radial ring bands through 0x801F3AB0 with radii
 *           0x40, 0x20, 8 and 0x10, each centred at x = 0x82 plus the
 *           mathSineFixed sample of phase 0x100 times (bound - byte * slope)
 *           divided by 0x1000 and y = byte + 10 plus the mathCosineFixed sample
 *           of the same phase and scale, with the (bound, slope) pairs
 *           (0x10E, 9), (0xF0, 8), (0xB4, 6) and (0x78, 4) and every band shaded
 *           by byte * 12 capped at 0x30. Its 0x28-byte frame keeps $ra and
 *           $s0-$s2 across the calls and it has one exit through $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialRingBurst(void) {
  s32 graph_value;
  s32 radius;
  s32 shade;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph_value = 0x2A5;
  } else {
    graph_value = 0xB5;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, graph_value, 0);
  appendRenderPrim(4, 0xC);

  if (scratchpadWorkPointer[9] < 0xFF) {
    scratchpadWorkPointer[9]++;
  }

  if (scratchpadWorkPointer[9] < 0x15) {
    radius = 0x20;
  } else {
    radius = 0x20 + (scratchpadWorkPointer[9] - 0x14) * 20;
  }
  radius = radius > 0x1F4 ? 0x1F4 : radius;
  if (scratchpadWorkPointer[9] >= 0x15) {
    shade = 0x80 + (scratchpadWorkPointer[9] - 0x14) * 12;
  } else {
    shade = 0x80;
  }
  shade = shade > 0xFF ? 0xFF : shade;
  renderRadialSixtyBlack(0x82, scratchpadWorkPointer[9] + 0xA, radius, shade);

  shade = scratchpadWorkPointer[9] * 12;
  shade = shade > 0x30 ? 0x30 : shade;
  renderRadialRingBand(
      0x82 + mathSineFixed(0x100) *
                 (270 - scratchpadWorkPointer[9] * 9) / 0x1000,
      scratchpadWorkPointer[9] + 10 +
          mathCosineFixed(0x100) *
              (270 - scratchpadWorkPointer[9] * 9) / 0x1000,
      0x40, shade);

  renderRadialRingBand(
      0x82 + mathSineFixed(0x100) *
                 (240 - scratchpadWorkPointer[9] * 8) / 0x1000,
      scratchpadWorkPointer[9] + 10 +
          mathCosineFixed(0x100) *
              (240 - scratchpadWorkPointer[9] * 8) / 0x1000,
      0x20, shade);

  renderRadialRingBand(
      0x82 + mathSineFixed(0x100) *
                 (180 - scratchpadWorkPointer[9] * 6) / 0x1000,
      scratchpadWorkPointer[9] + 10 +
          mathCosineFixed(0x100) *
              (180 - scratchpadWorkPointer[9] * 6) / 0x1000,
      0x8, shade);

  renderRadialRingBand(
      0x82 + mathSineFixed(0x100) *
                 (120 - scratchpadWorkPointer[9] * 4) / 0x1000,
      scratchpadWorkPointer[9] + 10 +
          mathCosineFixed(0x100) *
              (120 - scratchpadWorkPointer[9] * 4) / 0x1000,
      0x10, shade);

}
