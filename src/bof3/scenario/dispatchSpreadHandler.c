#include "bof3/bof3.h"

typedef void (*Scena0300WorkByte1Handler)(void);

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
/* @source 0x801FCF50 @kind data */
extern Scena0300WorkByte1Handler spreadHandlerTable[];

/* @source 0x801F7508
 * @behavior Reads the work-object pointer at scratchpad cell 0x1F800044 and
 * dispatches through the overlay-local table at 0x801FCF50 using the object's
 * unsigned byte at offset 1. The table contains handlers 0x801F754C,
 * 0x801F78E0 and 0x801F7A14. Takes no arguments, performs no stores of its
 * own and discards the handler result; the caller must supply a valid index.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSpreadHandler(void) {
  spreadHandlerTable[scratchpadWorkPointer[1]]();
}
