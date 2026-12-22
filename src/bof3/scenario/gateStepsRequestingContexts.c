#include "bof3/scenario/scena00_internal.h"

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

void func_801C16B8(void);

/* @behavior Entry 5 of the overlay progress-handler table at D_801FE970 that
 * callProgressHandler2 indexes with the signed
 * byte D_80146874: it drives the shared sub-state byte D_80146875 through six
 * steps. Sub-state 0 seeds the front selector context through
 * resolveFrontSelection(2, 0x4E0000, 0x340000, 0x85), stores 0xFF in D_80143F1F and
 * advances to 0x64. Sub-state 0x64 waits for the shared halfword D_80143F00 to
 * read 2, then asks findFreeRecord for an object index and, unless that index
 * reads 0xFF, seeds that object row of the 0x74-byte table at recordTable
 * (+0 = 1, +5 = 0x57) before advancing to 1. Sub-state 1, at progress byte 1,
 * seeds the front selector context resolveFrontSelection(0x35, 0x3D8000, 0xD8000,
 * 0x83), stores 0xFF in frontRequestKindState and D_80143F1F and advances to 2, then falls
 * through to sub-state 2, which at progress byte 2 seeds
 * resolveFrontSelection(0x35, 0x138000, 0x180000, 0x84) and advances to 3. Sub-state 3,
 * at progress byte 6, raises the shared byte overlayDrawMode to 1 and advances to 4.
 * Sub-state 4, at progress byte 8, runs func_801C16B8, setSharedFlagBit with the
 * shared word D_8014686C and 7, resolveFrontSelection(0x73, 0x1B0000, 0x210000, 3) and
 * releaseFrontendOverlay, clears flag bit 3 of the mode halfword D_80146258, and returns
 * the overlay to handler 0 by clearing the progress byte at 0x80146864,
 * D_80146874 and the sub-state byte. Any other sub-state value does nothing. It
 * takes no arguments, returns nothing, and its 0x20-byte frame keeps $ra plus
 * the two saved registers that hold the sub-state address and the address of
 * the progress byte.
 * @source 0x801FBA70
 * @status exact
 * @match 100.00
 * @residual none
 */
void gateStepsRequestingContexts(void) {
    u8 *state;

    state = &D_80146875;
    switch (*state) {
    case 0:
        resolveFrontSelection(2u, 0x4e0000u, 0x340000u, 0x85u);
        D_80143F1F = 0xffu;
        *state = 0x64u;
        break;

    case 0x64: {
        u8 *row;
        u8 object_index;

        if (D_80143F00 != 2u) {
            break;
        }
        object_index = findFreeRecord();

        if (object_index != 0xffu) {
            row = &recordTable[(u32)object_index * 0x74u];
            row[0] = 1u;
            row[5] = 0x57u;
        }
        *state = 1u;
        break;
    }

    case 1:
        if (*(u8 *)&g_ScenarioProgress == 1u) {
            resolveFrontSelection(0x35u, 0x3d8000u, 0xd8000u, 0x83u);
            frontRequestKindState = 0xffu;
            D_80143F1F = 0xffu;
            *state = 2u;
        }
        /* Falls through. */
    case 2:
        if (*(u8 *)&g_ScenarioProgress == 2u) {
            resolveFrontSelection(0x35u, 0x138000u, 0x180000u, 0x84u);
            D_80146875 = 3u;
        }
        break;

    case 3:
        if (*(u8 *)&g_ScenarioProgress == 6u) {
            overlayDrawMode = 1u;
            *state = 4u;
        }
        break;

    case 4:
        if (*(u8 *)&g_ScenarioProgress != 8u) {
            break;
        }
        do {
            func_801C16B8();
            setSharedFlagBit(D_8014686C, 7);
            resolveFrontSelection(0x73u, 0x1b0000u, 0x210000u, 3u);
            D_80146258 = (u16)(D_80146258 & 0xfff7u);
            releaseFrontendOverlay();
            *(u8 *)&g_ScenarioProgress = 0;
            D_80146874 = 0;
            *state = 0u;
        } while (0);
        break;
    }
}
