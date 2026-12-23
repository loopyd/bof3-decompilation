#include "bof3/bof3.h"

/* Shared gate byte at 0x80149332. Other overlays test this byte before
 * advancing the front-end work state. */
extern u8 viewGateState; /* @source 0x80149332 @kind unknown */

/* Scratchpad work-record pointer cell. Each access group re-materialises the
 * cell through its fixed address, as the original reads the record again
 * after the byte store. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */

/* Shared palette-stage serial advanced once per call. */
extern u8 paletteStageSerial; /* @source 0x80145988 @kind unknown */

/* Overlay radial shade fan drawer at 0x801F2ED4. */
void renderWedgesFadingBlack(s32 arg0, s32 arg1);

typedef struct {
  u16 row[8][32];
} PaletteBank;

/* @source 0x801F3228
 * @behavior When the shared gate byte 0x80149332 is zero, initializes the
 *           scratchpad work record read through pointer cell 0x1F800044:
 *           stores word 0x1F8000 at +0x34, word 0 at +0x70 and word 0x1A0000
 *           at +0x38, clears bit 6 of byte +0, stores halfword 0xFF00 at +0x3E
 *           and increments byte +4. It then clears the 32 entries of the shadow
 *           colour-row block at 0x80037800 selected by work byte +0x27, its
 *           block and sub-block split at 0x200 and 0x40 bytes, advances the
 *           shared palette-stage serial 0x80145988, and writes 0 to byte +0xB
 *           and 2 to byte +0xA. Every path then calls the overlay fan drawer at
 *           0x801F2ED4 with radius 0x12C and shade 0xFF. Takes no arguments and
 *           returns nothing; the 0x18-byte frame holds ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeShadowRowDraw(void) {
  u8 *work;
  u8 *state;
  u8 index;
  s32 i;

  if (viewGateState == 0) {
    work = scratchpadWorkPointer;
    *(u32 *)(work + 0x34) = 0x1F8000;
    *(u32 *)(work + 0x70) = 0;
    *(u32 *)(work + 0x38) = 0x1A0000;
    work[0] = work[0] & 0xBF;
    state = scratchpadWorkPointer;
    *(s16 *)(work + 0x3E) = -256;
    state[4] = state[4] + 1;
    for (i = 0; i < 0x20; i++) {
      index = scratchpadWorkPointer[0x27];
      PSX_PTR(PaletteBank, 0x80037800u)[index >> 3].row[index & 7][i] = 0;
    }
    paletteStageSerial = paletteStageSerial + 1;
    scratchpadWorkPointer[0xB] = 0;
    scratchpadWorkPointer[0xA] = 2;
  }
  renderWedgesFadingBlack(0x12C, 0xFF);
}
