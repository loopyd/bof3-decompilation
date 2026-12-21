#include "bof3/bof3.h"

/* Shared front-end mode byte at 0x80143BB0. The expiry path writes the
 * constant 2 into it through its own `lui`/`sb` pair; the shared map carries
 * this address. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind unknown */

/* Shared status byte that receives the mode constant 2.
 * @source 0x80149333 @kind data
 */
extern u8 D_80149333;

/* Shared halfword counter that the running countdown steps.
 * @source 0x8014932A @kind data
 */
extern u16 D_8014932A;

/* Four bytes 00 01 00 FF, that is 0, 1, 0 and -1 read as signed steps. The row
 * sits at 0x801F2E58, directly after the five-word work-step handler run
 * 0x801F2E44 that this overlay's dispatcher at 0x801F2C04 indexes, inside the
 * same reviewed textbin span. No image word points at it: it is read only by
 * this handler's indexed load.
 * @source 0x801F2E58 @kind table
 */
extern u8 D_801F2E58[];

/* Published scratch work record: the original materialises this pointer cell
 * with its own `lui 0x1F80` plus load at displacement 0x44 on every one of the
 * three paths that reads it, so the cell is a fixed-address symbol rather than
 * the constant-address accessor, whose shared base would stay live across the
 * call in a saved register.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Shared front-end action dispatcher of the main executable. */
void startFrontendAction(u32 arg0); /* @source 0x80150224 */

/* @source 0x801F2D4C
 * @behavior Entry 3 of the overlay's work-step handler run at 0x801F2E44, the
 *           run its dispatcher at 0x801F2C04 indexes with work-record byte 0x01
 *           scaled by four, entered after the cue toggle at 0x801F2CF0 has
 *           armed the record countdown with 0x3C. It decrements the work-record
 *           countdown byte at offset 0x09 of the record published at the
 *           scratchpad pointer cell 0x1F800044 and reloads that cell on each
 *           path. While the countdown is still nonzero it reads the step table
 *           at 0x801F2E58 with the countdown masked to its low two bits,
 *           publishes mode 2 in the shared status byte 0x80149333 and adds four
 *           times the signed byte to the shared halfword D_8014932A, wrapping
 *           modulo 65536. On the frame the countdown reaches zero it calls the
 *           main executable's front-end action dispatcher startFrontendAction with
 *           argument 1, stores the mode constant 2 into the shared mode byte
 *           0x80143BB0 and advances the reloaded record byte 0x01 to 4, handing
 *           the run on to entry 4 at 0x801F2DFC. Takes no arguments, reads only
 *           the countdown byte, the pointer cell and the step table, returns
 *           nothing, and its 0x18-byte frame keeps only $ra at 0x10.
 * Representation note. Reading the cell through the SPAD_PTR_SLOT accessor
 * measured 33 of 44 instructions at 184 bytes: the constant accessor kept its
 * base in a saved register across the call and added a save/restore pair.
 * One shared named pointer local measured 41 of 44 at the original 176 bytes,
 * the else arm's reload landing in $v1 where the original builds it in $v0.
 * One named pointer local per reload point measures 44 of 44 at 176 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownTableStep(void) {
  u8* work;
  u8* again;
  u8* tick;
  u8 count;
  u8 step;

  work = D_1F800044;
  count = (u8)(work[9] - 1u);
  work[9] = count;
  if (count == 0u) {
    startFrontendAction(1);
    again = D_1F800044;
    D_80143BB0 = 2;
    again[1] = 4u;
  } else {
    tick = D_1F800044;
    step = D_801F2E58[tick[9] & 3];
    D_80149333 = 2;
    D_8014932A = (u16)(D_8014932A + (s32)(s8)step * 4);
  }
}
