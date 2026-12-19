#include "bof3/bof3.h"

extern s8 D_80146872;
/* @source 0x801F6D6C @kind table */
extern u32 workProgressHandlerTable[];

/* @source 0x801F6C04
 * @behavior Reads the signed progress byte at 0x80146872 and calls the
 * function at that index from 0x801F6D6C with no arguments. Seven pointers
 * start there. The record dispatcher starts at the fifth pointer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchWorkProgress(void) {
  ((void (*)(void))workProgressHandlerTable[(s8)D_80146872])();
}
