#include "bof3/world/area03004_internal.h"

/* @source 0x801DC93C
 * @behavior AREA030 work-record step, entry 2 of the five-entry handler table at
 * 0x801E22D0 that appendDimTileStep dispatches
 * through byte 3 of the scratch work record published at the scratchpad cursor
 * 0x1F800044. It decodes the shared pad state GAME_FRONT_PAD_STATE masked by 0xA000
 * through decodePadDirection and steps the shared handler-selector byte handlerSelectorState
 * over its 0..2 range: pad bit 0x8000 decrements it, wrapping a negative byte
 * to 2, and pad bit 0x2000 increments it, wrapping to 0 above 2, both with cue
 * 0x100. Otherwise, while a bit shared with the pressed mask padCancelMaskState is
 * set, it submits requestAudioGainIncrease with (0, 0, 0x14, 0x10),
 * dispatches cue 0x106, steps the shared state byte panelPhaseState (3 or 4 to 5, 8
 * to 0xB, 0xE to 0xF), clears the byte 0x8014428B and publishes 4 into the
 * record dispatch byte 3. Otherwise, while a bit shared with the confirm mask
 * confirmPadMaskState is set, it dispatches cue 0x103 and steps that state byte per
 * selector value: selector 0 turns 8 into 0xB and 0xE into 0xF, selector 1
 * turns 3 or 4 into 5 and 0xE into 0xF, and selector 2 turns 3 or 4 into 5 and
 * 8 into 0xB, each step with cue 0x102, after which it increments the record
 * dispatch byte 3. While that byte still holds 2, masked selectors 0, 1 and 2
 * read unsigned halfword text offsets from 0x800100A0, 0x800100C0 and
 * 0x800100DE. It adds the 0x80010000 base and calls drawEncodedTextAt as
 * (0x1D, 0x14, 0, 0xFF, base + offset), then submits drawCursorMarker with
 * (selector * 48 + 0x58, 0x2E, 0).
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepSelectorPadRow(void) {
    u16* pad;
    u32 dir;
    u8* record;
    u8* selp;
    u8* state;

    pad = &GAME_FRONT_PAD_STATE;
    dir = decodePadDirection(*pad & 0xA000u);
    if (dir & 0x8000u) {
        queueFrontendCue(0x100);
        selp = &handlerSelectorState;
        *selp = *selp - 1;
        if ((s8)*selp < 0) {
            *selp = 2;
        }
    } else if (dir & 0x2000u) {
        queueFrontendCue(0x100);
        selp = &handlerSelectorState;
        *selp = *selp + 1;
        if (*selp >= 3) {
            *selp = 0;
        }
    } else if (*pad & padCancelMaskState) {
        requestAudioGainIncrease(0, 0, 0x14, 0x10);
        queueFrontendCue(0x106);
        state = &panelPhaseState;
        if (*state == 3 || *state == 4) {
            *state = 5;
        } else if (*state == 8) {
            *state = 0xB;
        } else if (*state == 0xE) {
            *state = 0xF;
        }
        padPressedTransitionCleared = 0;
        record = scratchpadWorkPointer;
        record[3] = 4;
    } else if (*pad & confirmPadMaskState) {
        queueFrontendCue(0x103);
        if (handlerSelectorState == 0) {
            if (panelPhaseState == 8) {
                queueFrontendCue(0x102);
                panelPhaseState = 0xB;
            } else if (panelPhaseState == 0xE) {
                queueFrontendCue(0x102);
                panelPhaseState = 0xF;
            }
        } else if (handlerSelectorState == 1) {
            if (panelPhaseState == 3 || panelPhaseState == 4) {
                queueFrontendCue(0x102);
                panelPhaseState = 5;
            } else if (panelPhaseState == 0xE) {
                queueFrontendCue(0x102);
                panelPhaseState = 0xF;
            }
        } else {
            if (panelPhaseState == 3 || panelPhaseState == 4) {
                queueFrontendCue(0x102);
                panelPhaseState = 5;
            } else if (panelPhaseState == 8) {
                queueFrontendCue(0x102);
                panelPhaseState = 0xB;
            }
        }
        record = scratchpadWorkPointer;
        record[3] = record[3] + 1;
    }

    if (scratchpadWorkPointer[3] == 2) {
        switch (handlerSelectorState & 3) {
        case 0:
            drawEncodedTextAt(0x1Du, 0x14, 0, 0xFFu,
                          0x80010000u + (u32)handlerSelectorTextOffset);
            break;
        case 1:
            drawEncodedTextAt(0x1Du, 0x14, 0, 0xFFu,
                          0x80010000u + (u32)selector1TextOffset);
            break;
        case 2:
            drawEncodedTextAt(0x1Du, 0x14, 0, 0xFFu,
                          0x80010000u + (u32)selector2TextOffset);
            break;
        default:
            break;
        }
        drawCursorMarker((u16)(handlerSelectorState * 48u + 0x58u), 0x2Eu, 0);
    }
}
