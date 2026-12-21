#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell of the shared main executable. The
 * original re-reads the cell before every access of the body, because a store
 * through the pointer may alias the cell itself, so the source keeps the
 * named-symbol form and evaluates it again at each access.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Front-end record table of the shared main-executable data segment: 0x74-byte
 * rows based at 0x80143FC8, allocated by the record allocator below. The two
 * bytes this body seeds keep their own address-derived symbol because the
 * original re-materialises the base and adds the scaled row offset for each
 * store: row byte 0 is the occupancy flag at 0x80143FC8 and row byte 5 is the
 * handler selector at 0x80143FCD.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind unknown */
extern u8 frontEntryHandlerState[];

/* Record allocator of the shared EXE image, outside this payload: it answers
 * the index of the next free 0x74-byte row of the front-end record table, or
 * 0xFF when every row is occupied. The original stores the answer straight into
 * the work byte and only then compares that byte, so this overlay sees the
 * byte-wide return type.
 */
u8 findFreeRecord(void); /* @source 8019601C */

/* Shared update helper of the shared EXE image, outside this payload. This
 * body calls it on every entry and discards any result. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* Cue dispatcher of the shared EXE image, outside this payload: it takes the
 * cue id in a whole word, the call passing the work halfword 0x2C biased by
 * 0x100 without narrowing or masking it. */
void queueFrontendCue(u32 cue_id); /* @source 8015DF18 */

/* @source 0x801CFD40
 * @behavior Overlay step of the front-end work object read through the
 *           scratchpad pointer cell 0x1F800044: it runs the shared update
 *           helper advanceFrontWorkSequence and returns while the work halfword 0x58 does
 *           not read 0x0A. When it does, the body claims a front-end record
 *           through the allocator findFreeRecord, stores the answer in the work
 *           byte 0x0B and, unless that byte reads 0xFF, seeds the 0x74-byte row
 *           at 0x80143FC8 it indexes: row byte 0 takes 1, the occupancy flag,
 *           and row byte 5 takes the handler selector 0x3A. Both stores rebuild
 *           the row offset from a fresh read of the work byte, so the whole
 *           multiply-by-0x74 chain runs twice. The body then hands the cue id
 *           0x100 plus the work halfword 0x2C to the cue dispatcher
 *           queueFrontendCue, clears the work byte 0x07 and increments the work
 *           step counter byte 0x02. It takes no arguments and returns nothing.
 *           The 0x18-byte frame keeps $ra at 0x10, the 0xFF test carries the
 *           first shift of the row chain in its delay slot and the cue bias is
 *           materialised in the delay slot of its call. The 268-byte span is
 *           byte-identical to the span at the same offset of the plp015,
 *           plp056, plp257, plp457, plp567 and plp578 overlays, none of which
 *           has a source for it yet, so those copies are evidence of one shared
 *           handler and not a lift of this target.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimFrontRecordRow(
    void) {
  advanceFrontWorkSequence();
  if (*(u16*)(D_1F800044 + 0x58) == 0x0A) {
    D_1F800044[0x0B] = findFreeRecord();
    if (D_1F800044[0x0B] != 0xFFu) {
      recordTable[(u32)D_1F800044[0x0B] * 0x74u] = 1;
      frontEntryHandlerState[(u32)D_1F800044[0x0B] * 0x74u] = 0x3A;
    }
    queueFrontendCue(*(u16*)(D_1F800044 + 0x2C) + 0x100);
    D_1F800044[0x07] = 0;
    D_1F800044[0x02] += 1;
  }
}
