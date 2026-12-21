#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell of the shared main executable. The
 * original loads this cell ahead of frame creation for the countdown read, then
 * re-reads it after the countdown store, after the expiry cue call, before the
 * seeded row route read, before each work byte store that follows a call and
 * again at the shared tail, because a store through the pointer may alias the
 * cell itself. The source keeps the named cell and evaluates it again at every
 * access.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Movement offset tables of the shared main-executable data section: eight-byte
 * records holding the first-coordinate offset at 0x80181B94 and the
 * second-coordinate offset at 0x80181B98, selected by the active work area
 * route byte at offset 0x08. The original scales that byte by eight once, which
 * is element index route times two, and doubles each offset before it adds it,
 * so both bases stay their own symbol. This target generated
 * undefined_syms_auto.txt binds both addresses.
 * @source 0x80181B94 @kind table
 */
extern s32 routeOffsetXTable[];
/* @source 0x80181B98 @kind table
 */
extern s32 routeOffsetYTable[];

/* Animation byte column of the shared work-record table, 0x98-byte records
 * based at 0x80146888: the byte at 0x801468FC is field 0x74 of a record. This
 * body raises bit 0 of that byte for the record the range-0 slot search
 * reports, and the original multiplies the record slot by 0x98 against this
 * column base instead of adding a row offset to the table base, so the column
 * keeps an address-derived symbol of its own.
 * @source 0x801468FC @kind unknown
 */
extern u8 workRecordAnimationTable[];

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8. This body addresses two row fields through their
 * own absolute symbols, because the original re-materialises each field base
 * and adds the scaled row offset again instead of keeping one row base.
 * @source 0x80143FD0 @kind unknown
 */
extern u8 D_80143FD0[];
/* Row field of the same 0x74-byte front-end row as D_80143FD0, two bytes on.
 * @source 0x80143FD2 @kind unknown
 */
extern u8 D_80143FD2[];

/* Cue dispatcher of the shared EXE image, outside this payload. This body
 * passes the work record unsigned halfword 0x2C plus 0x100 on expiry and the
 * literal cue 0x10B on both the marked-slot path and the seeded-row path, and
 * this payload drain claim handler and preceding step declare the same
 * prototype.
 */
void queueFrontendCue(u32 cue); /* @source 8015DF18 */

/* Readiness poll helper of the shared EXE image, outside this payload. This
 * body calls it last on every path and discards the returned byte, and this
 * payload preceding step declares the same prototype.
 */
extern u8 stepActiveWorkSequence(void); /* @source 8014DAEC */

/* No-argument slot search of the shared EXE image, outside this payload: it
 * projects the same active work area with the undoubled offsets of
 * 0x80181B94 and 0x80181B98 and walks the 0x74-byte front-end rows at
 * 0x80143FC8 whose byte 0 reads nonzero and whose byte 5 reads 0x17. It answers
 * the signed slot of the first row it accepts, or -1 when none is. This body
 * seeds the row that search reports and records the slot, so the answer is read
 * as a signed byte and tested against -1, and the exact step test at
 * 0x801CF1A4 of this payload declares the same prototype.
 */
s8 func_801B5AE4(void);

/* Range slot search of the shared EXE image, outside this payload: it walks the
 * 0x74-byte front-end rows whose byte 5 reads 0x30 and answers the signed slot
 * of the first row that holds the supplied point at the supplied range, or -1
 * when no row does. This body passes the projected point at range 0 and raises
 * the animation bit of the answered row. The exact step test at 0x801CF1A4 of
 * this payload declares the same prototype.
 */
extern s8 findProjectedWorkSlot(s32 x, s32 y, s32 range); /* @source 0x801BDE14 */

/* Map-code claim handler of this same payload, the row at 0x801CEC28 lifted as
 * claimCodesItemName5: it narrows both arguments to the signed cell pair the
 * map probe and the record claim take, probes the cell code through the shared
 * readMapCellCode and claims a front-end row for the codes it accepts. It
 * answers one when a row was claimed and zero otherwise, and this body tests
 * only the low byte of that answer, so the declared return is that byte. Both
 * cell offsets are signed sixteen-bit values, so the original converts each
 * retry index to that width before the call, and this prototype keeps the
 * signed widths because they produce that conversion at the three call sites.
 */
u8 claimCodesItemName5(
    s16 col, s16 row);

/* @source 0x801CE7B8
 * @behavior Work byte 3 == 1 step of this overlay: the body address appears
 *           once in the payload bytes, at the pointer word 0x801D057C, entry 1
 *           of the three-entry code-pointer handler run the byte-3 dispatcher
 *           callWorkTable0578 at 0x801CE674 indexes with work byte 3 scaled by
 *           four, and entry 6 of the thirty-word run based at 0x801D0564, so
 *           no jal in this payload names it. It reads the front-end work object
 *           published at the scratchpad pointer cell 0x1F800044 and, while its
 *           countdown byte 0x0A reads nonzero, decrements that byte and
 *           re-reads the cell; only a countdown that reaches zero runs the
 *           step, and every path closes by running the shared readiness helper
 *           stepActiveWorkSequence. On expiry the step first queues the cue computed
 *           from work halfword 0x2C plus 0x100 through the shared cue
 *           dispatcher queueFrontendCue, then asks the no-argument slot search
 *           func_801B5AE4 for a front-end row. When that search answers a slot
 *           other than -1 the step queues the literal cue 0x10B, writes 1 into
 *           byte 0x0A and the work route byte 0x08 into byte 0x08 of that
 *           0x74-byte row, copies the answered byte into work byte 0x06 and
 *           advances work byte 3; that seeded-row arm reaches the shared tail
 *           and advances work byte 3 a second time. Otherwise the step projects
 *           the work position by adding the doubled movement offsets of
 *           0x80181B94 and 0x80181B98 selected by route byte 0x08 to work words
 *           0x34 and 0x38, hands that pair to the range-0 slot search
 *           findProjectedWorkSlot and, unless that search answers -1, raises
 *           bit 0 of the animation byte 0x74 of the found work record through
 *           the column base 0x801468FC and queues the literal cue 0x10B. It
 *           then claims a front-end row at the projected point through this
 *           payload map-code claim claimCodesItemName5, passing the high half
 *           of each projected word: when that claim answers zero and the first
 *           word has a nonzero low half it retries one unit further on that
 *           axis, and when the retry also answers zero and the second word has
 *           a nonzero low half it retries one unit further on the second axis,
 *           discarding the last answer. The projected arm advances work byte 3
 *           once at the shared tail. It takes no arguments and returns nothing.
 *           The pointer-cell load that opens the body issues before frame
 *           creation, the 0x30-byte frame keeps the return address at 0x28 and
 *           the six saved registers at 0x24 through 0x10 across the calls, the
 *           range constant 0 is materialised in the delay slot of the branch
 *           that leaves the answer test, and on the seeded-row arm the first
 *           increment of work byte 3 issues in the delay slot of the jump to
 *           the shared tail that increments it the second time. The roles of
 *           work bytes 0x03, 0x06, 0x08 and 0x0A, of the two seeded row fields,
 *           of the cues and of the two slot searches are not established, so
 *           the name describes the observed step and they stay described by
 *           address or by the effect this step has on them. Shape evidence: the
 *           0x24C-byte span at 0x801CE7B8 compares with the exact lift at
 *           0x801CE9D4 of PLP467 over the payload bytes with four differing
 *           bytes, the intra-body jump word and the three call words to this
 *           payload own claim handler, and each shifts by the 0x21C delta
 *           between the two spans, so one body and its statement order are
 *           proven while the differences leave no clone. The exact lifts of the
 *           same body at 0x801CF8B4 of PLP016, 0x801CEFB0 of PLP267, 0x801CEDB4
 *           of PLP567 and 0x801CFADC of PLP056 share that statement order as
 *           well.
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueFoundSearchCell5(
    void) {
  u8 answer;
  s8 slot;
  s32 signed_answer;
  u8 route;
  u8 b8;
  s32 off;
  s32 x;
  s32 y;
  s16 cx;
  s16 cy;
  u8 claimed;

  if (D_1F800044[0x0A] != 0) {
    D_1F800044[0x0A] = D_1F800044[0x0A] - 1;
    if (D_1F800044[0x0A] == 0) {
      queueFrontendCue(*(u16*)(D_1F800044 + 0x2C) + 0x100);
      answer = func_801B5AE4();
      signed_answer = (s8)answer;
      if (signed_answer != -1) {
        queueFrontendCue(0x10B);
        b8 = D_1F800044[0x08];
        D_80143FD2[(u32)signed_answer * 0x74u] = 1;
        D_80143FD0[(u32)signed_answer * 0x74u] = b8;
        D_1F800044[0x06] = answer;
        D_1F800044[0x03] += 1;
      } else {
        route = D_1F800044[0x08];
        x = *(s32*)(D_1F800044 + 0x34) + routeOffsetXTable[route * 2] * 2;
        y = *(s32*)(D_1F800044 + 0x38) + routeOffsetYTable[route * 2] * 2;
        answer = findProjectedWorkSlot(x, y, 0);
        slot = (s8)answer;
        if (slot != signed_answer) {
          off = slot * 0x98;
          workRecordAnimationTable[off] |= 1;
          queueFrontendCue(0x10B);
        }
        cx = x >> 16;
        cy = y >> 16;
        claimed = claimCodesItemName5(
            cx, cy);
        if ((claimed & 0xFF) == 0) {
          if ((x & 0xFFFF) != 0) {
            claimed = claimCodesItemName5(
                cx + 1, cy);
          }
          if ((claimed & 0xFF) == 0 && (y & 0xFFFF) != 0) {
            claimCodesItemName5(
                cx, cy + 1);
          }
        }
      }
      D_1F800044[0x03] += 1;
    }
  }
  stepActiveWorkSequence();
}
