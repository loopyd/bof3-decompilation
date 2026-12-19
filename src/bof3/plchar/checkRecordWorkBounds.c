#include "bof3/bof3.h"

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. The three fields this body reads are the record word
 * x at row offset 0x34 (0x80143FFC), the record word y at row offset 0x38
 * (0x80144000) and the record halfword at row offset 0x3E (0x80144006). The
 * original re-materialises `lui at,0x8014` and adds the scaled row offset for
 * every access, so each field base stays its own address-derived symbol.
 * @source 0x80143FFC @kind unknown
 */
extern u8 effectGridXCoordinates[];
/* @source 0x80144000 @kind unknown */
extern u8 effectGridYCoordinates[];
/* @source 0x80144006 @kind unknown */
extern u8 entryHeightThresholdTable[];

/* Work-record table of the shared main-executable data segment: 0x140-byte
 * records based at 0x80145E90, counted by the byte at 0x80146254. This overlay
 * passes those records to the shared position gate below without reading a field
 * of its own, so the record stays a byte view here.
 * @source 0x80145E90 @kind table
 */
extern u8 partyWorkRecordTable[];
/* @source 0x80146254 @kind unknown */
extern u8 D_80146254;

/* Position gate owned by Game00 at 0x801BDD58. It checks the supplied point
 * and signed reference against the work record's bounds. The caller
 * zero-extends V0's low byte before testing it. The maintained declaration
 * uses u8; the original declared return width remains unproved. */
u8 matchesProjectedWorkBounds(s32 x, s32 y, s32 reference, s32 range, void* work); /* @source 0x801BDD58 */

/* @source 0x801CFB0C
 * @behavior Tests one front-end record's stored position against the work
 *           records of the shared main-executable data segment. The argument is
 *           the record slot: its 0x74-byte row offset selects the row word x at
 *           0x80143FFC, the row word y at 0x80144000 and the row halfword at
 *           0x80144006, the halfword entering the reference as a signed
 *           sixteen-bit value biased by 0x200. Starting at work record 1 and
 *           while the counter stays below the record count byte D_80146254, it
 *           passes that position triple, the range 1 and the 0x140-byte work
 *           record to the shared gate matchesProjectedWorkBounds and returns 1 as soon as
 *           that gate reports a match. Otherwise, and whenever the count byte is
 *           not above 1, it returns 0. Work record 0 is never tested. The
 *           original computes the row offset once outside the loop and keeps it
 *           in a saved register while each field access rebuilds its own symbol
 *           base; it computes the work-record address first in the loop body but
 *           stores it into the argument slot after the range constant. Neither
 *           this function's address nor any pointer to it appears in this
 *           payload, so it is an overlay entry reached from outside the payload
 *           and its prologue and return paths alone place the boundary. Its body
 *           is byte-identical to the exact plp025 overlay lift at 0x801CF738,
 *           which is why the statement order, operand forms and declaration
 *           style here are those of that body.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 checkRecordWorkBounds(u8 slot) {
  s32 i;
  u32 row;
  void* work;

  for (i = 1; i < D_80146254; i++) {
    row = (u32)slot * 0x74u;
    work = &partyWorkRecordTable[i * 0x140];
    if (matchesProjectedWorkBounds(*(s32*)(effectGridXCoordinates + row), *(s32*)(effectGridYCoordinates + row),
                      (s16)(*(u16*)(entryHeightThresholdTable + row) + 0x200), 1, work) != 0) {
      return 1;
    }
  }
  return 0;
}
