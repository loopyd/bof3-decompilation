#include "bof3/bof3.h"
#include "bof3/plchar/work_byte_b_step.h"

/* Scratchpad work-object pointer cell of the shared main executable. The body
 * reads it once ahead of frame creation for the byte it dispatches on and
 * re-reads it after every call and before every store, because a call or a store
 * through the pointer may change the record the cell points at, so the source
 * keeps the named-cell form and evaluates it again at each access the original
 * reloads.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

/* Front-end record pointer cell of the shared main executable. The body clears
 * byte 0x12B of the record this cell publishes when the step reports done. The
 * sibling lifts of this overlay publish their work record through the same cell
 * and its role here is not established, so it stays address-anchored.
 * @source 0x80146250 @kind unknown
 */
extern u8* publishedWorkRecordState;

/* State byte of the shared main executable that gates the done report of this
 * step: the third arm reports done only while this byte reads zero, so a nonzero
 * state suppresses the two clears. The sibling lifts of the plchar overlays read
 * the same cell but the roles they give it differ, so it stays address-anchored.
 * @source 0x80143BB0 @kind unknown
 */
extern u8 D_80143BB0;

/* Shared readiness helper of the main executable, outside this payload: it
 * answers an unsigned byte and this body only tests that byte for zero. Splat
 * binds its address through this target's generated undefined_funcs_auto.txt,
 * and the lifted siblings of this overlay call it the same way.
 * @source 0x8014DAEC
 */
extern u8 stepActiveWorkSequence(void);

/* Shared main-executable resource request helper. The body hands it the work
 * object's unsigned byte 0x08 as the requested id and discards any answer; the
 * exact sibling lift of this body in plp27a/00 declares the same prototype.
 * @source 0x8014D6B8
 */
extern void selectActiveWorkSequence(u32 id);

/* Shared no-argument update helper of the main executable, outside this payload;
 * the lifted siblings of this overlay call it the same way.
 * @source 0x8014D978
 */
extern void advanceFrontWorkSequence(void);

/* @source 0x801CEC30
 * @behavior Work-step handler of the scratch work object read through the
 *           pointer cell 0x1F800044. Its only in-image reference is the word
 *           0x801CFB98, entry 5 of this payload's sixteen-word code-pointer run
 *           based at 0x801CFB84, and no jal in this payload names it, so it is
 *           reached through the run alone and is an overlay entry called from
 *           outside the payload. The body dispatches on the unsigned byte 0x0B
 *           of the work object and keeps one done flag across the dispatch,
 *           which is why the flag survives the calls in a callee-saved register.
 *           When byte 0x0B is zero the body only polls the shared readiness
 *           helper stepActiveWorkSequence and reports done as soon as that helper answers
 *           nonzero. When byte 0x0B is one it polls the same helper and, once the
 *           helper answers nonzero, passes the work object's unsigned byte 0x08
 *           to the shared resource request helper selectActiveWorkSequence and writes 2 into
 *           byte 0x0B so the next dispatch takes the third arm; this arm never
 *           reports done. For every other value of byte 0x0B the body runs the
 *           shared no-argument update helper advanceFrontWorkSequence and reports done
 *           whenever the state byte 0x80143BB0 reads zero, so a nonzero state
 *           suppresses the clear. Both polling arms and the third arm leave their
 *           answer in the one flag, which is tested once. When the flag is set
 *           the handler clears the work-object byte 0x2B and then the state byte
 *           0x12B of the front-end record published at 0x80146250, re-reading
 *           both pointer cells for the two stores. The roles of work byte 0x0B,
 *           of work byte 0x2B and of the requested resource are not established
 *           here, so the name describes the observed step and keeps the address;
 *           the 0x18-byte frame only keeps $ra at 0x14 and the flag register at
 *           0x10 across the calls, every arm joins on one epilogue, and the slots
 *           after the dispatch byte and after each tested helper answer stay
 *           nops.
 *
 * Shape note: the 0xEC-byte body is instruction-for-instruction identical to the
 * exact lifted body at 0x801CF35C of plp27a, which differs in exactly two words,
 * the `j` displacements into its own interior label, so that sibling is the
 * seed's evidence. The two `j` words encode the function's own base address, so
 * this is relocation-different shape evidence and not a clone; no other copy of
 * this body carries source.
 * @status exact
 * @match 100.00
 * @residual none
 */
PLCHAR_DEFINE_WORK_BYTE_B_STEP(
    stepClearReportsDone,
    D_1F800044, publishedWorkRecordState, D_80143BB0,
    stepActiveWorkSequence, selectActiveWorkSequence, advanceFrontWorkSequence)
