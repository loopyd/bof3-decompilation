#include "bof3/bof3.h"

typedef void (*Scena0300WorkByte1Handler)(void);

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
/* @source 0x801FCFA0 @kind data */
extern Scena0300WorkByte1Handler rectHandlerTable[];

/* @source 0x801F844C
 * @behavior Reads the work-object pointer at scratchpad cell 0x1F800044 and
 * dispatches through the overlay-local table at 0x801FCFA0 using the object's
 * unsigned byte at offset 1. The table contains handlers 0x801F8490,
 * 0x801F853C and 0x801F85DC. Takes no arguments, performs no stores of its
 * own and discards the handler result; the caller must supply a valid index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchRectHandler(void) {
  rectHandlerTable[scratchpadWorkPointer[1]]();
}
