#include "bof3/bof3.h"
#include "bof3/emi/dispatchers.h"

typedef void (*Scena1500FrameHandler)(void);

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern Scena1500FrameHandler D_801FE5CC[];

/* @source 0x801F8A5C
 * @behavior Dispatches the overlay's axis-motion handler from the scratchpad
 * work object: reads the work-object pointer cell at 0x1F800044, takes its
 * unsigned state byte at offset 1, scales it by four and invokes that entry of
 * the overlay-local handler table continuation at 0x801FE5CC, which is entry 20
 * of the 27-entry handler run at 0x801FE57C and holds seven in-image code
 * pointers (0x801F8AA0 seedAxisMotionCue, 0x801F8BC4 advanceWorkTripleRender,
 * 0x801F8C78 storeNegatedTripleStep, 0x801F8D30 advanceReflectedValueRender,
 * 0x801F8EA8 advanceVectorCue, 0x801F8F4C subtractWorkTripleRender and
 * 0x801F9000 callWorkReset); it reads no other state and writes none, and the
 * 0x18-byte frame only keeps $ra across the indirect call. The dispatchers at
 * 0x801F6F38, 0x801F77F8 and 0x801F87B4 read the same work byte through
 * earlier entries of that run.
 * @status exact
 * @match 100.00
 * @residual none
 */
EMI_DEFINE_DISPATCHER(EMI_DISPATCH_WORK_BYTE_1, dispatchAxisMotion, D_801FE5CC);