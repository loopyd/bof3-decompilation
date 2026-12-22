#include "bof3/bof3.h"

/* Direction helper of the resident executable. */
extern s32 decodePadDirection(u32 arg0); /* @source 0x8014E640 @kind function */

/* Cue dispatcher of the resident executable. */
extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 @kind function */

/* Shared pressed-pad state halfword of the main executable. */
extern u16 GAME_FRONT_PAD_STATE; /* @source 0x80145AA8 @kind data */

/* First byte of the overlay text table blob selects the 96-byte grid block. */
extern u8 cardGridResourceTable; /* @source 0x801DAAA8 @kind data */

/* The selected 96-cell byte table base of this overlay. */
extern u8 D_801DAAAC[]; /* @source 0x801DAAAC @kind data */

/* Grid cursor column, grid cursor row and chosen card count. */
extern s8 D_801DB0D4; /* @source 0x801DB0D4 @kind data */
extern s8 D_801DB0D8; /* @source 0x801DB0D8 @kind data */
extern u8 D_801DB0D0; /* @source 0x801DB0D0 @kind data */

/* Chosen card-id run of this overlay. */
extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */

/* Overlay phase byte advanced by the final confirm action. */
extern u8 D_801F294E; /* @source 0x801F294E @kind data */

/* @source 0x801DA114
 * @behavior Input handler for the card grid of this overlay. It reads the pad
 *           through decodePadDirection on the masked halfword 0x80145AA8, locates
 *           the current cell in the 96-byte block of 0x801DAAAC selected by
 *           byte 0 of 0x801DAAA8 using cursor column 0x801DB0D4 and row
 *           0x801DB0D8, and moves the cursor on direction bits 0x1000, 0x4000,
 *           0x8000 and 0x2000, skipping zero cells and wrapping rows through
 *           seven and columns through eleven, with cue 0x100 and the special
 *           column jumps to nine or zero when the cell byte is between one and
 *           five. When bit 0x40 of the pad is set it switches on the cell byte:
 *           values one and two change the chosen count at 0x801DB0D0 through
 *           cue 0x103 or cue 0x107 at its limits, value three advances the
 *           overlay phase byte 0x801F294E, value four sets pad bit 0x800, and
 *           any other value stores the cell byte into 0x801DB080 at the chosen
 *           count and advances that count while it is below four. It then
 *           handles pad bit 0x20, direction bits 0xA or pad bit 0x80 and
 *           direction bits 4 or 1 as count increment or decrement with cue
 *           0x101, pad bit 0x10 as a cue 0x106 sentinel write at
 *           0x801DB080[count], and pad bit 0x800 as cue 0x104, clearing the
 *           trailing sentinel run of 0x801DB080 and advancing 0x801F294E.
 *           The final path returns one only after the 0x800 confirm and zero
 *           on every other path.
 * @status partial
 * @match 76.67
 * @residual 322 of 420 instructions match at 1640 of 1680 bytes. The scalar
 *           table index, pointer-dereferenced movement loops, direct pad
 *           accesses, switch on the cell byte and two-pass sentinel clearing
 *           recover most of the movement and confirm paths; the remaining gap
 *           is the table-base add scheduling in the movement loops and the
 *           per-branch register setup order.
 */
s32 handleCardGridInput(void) {
  u32 dirs;
  u8 *cell;
  u8 value;
  s32 count;
  s32 i;

  dirs = decodePadDirection(GAME_FRONT_PAD_STATE & 0xF00F);
  cell = D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4;

  if ((dirs & 0x1000) != 0) {
    queueFrontendCue(0x100);
    do {
      D_801DB0D8 = D_801DB0D8 - 1;
      if (D_801DB0D8 < 0) {
        D_801DB0D8 = 7;
      }
    } while (*(D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4) == 0);
  } else if ((dirs & 0x4000) != 0) {
    queueFrontendCue(0x100);
    do {
      D_801DB0D8 = D_801DB0D8 + 1;
      if (D_801DB0D8 >= 8) {
        D_801DB0D8 = 0;
      }
    } while (*(D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4) == 0);
  } else if ((dirs & 0x8000) != 0) {
    queueFrontendCue(0x100);
    if (*cell != 0 && *cell < 6) {
      D_801DB0D4 = 9;
    } else {
      do {
        D_801DB0D4 = D_801DB0D4 - 1;
        if (D_801DB0D4 < 0) {
          D_801DB0D4 = 11;
        }
      } while (*(D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4) == 0);
    }
  } else if ((dirs & 0x2000) != 0) {
    queueFrontendCue(0x100);
    if (*cell != 0 && *cell < 6) {
      D_801DB0D4 = 0;
    } else {
      do {
        D_801DB0D4 = D_801DB0D4 + 1;
        if (D_801DB0D4 >= 12) {
          D_801DB0D4 = 0;
        }
      } while (*(D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4) == 0);
    }
  }

  cell = D_801DAAAC + cardGridResourceTable * 96 + D_801DB0D8 * 12 + D_801DB0D4;
  if ((GAME_FRONT_PAD_STATE & 0x40) != 0) {
    switch (*cell) {
    case 1:
      if (D_801DB0D0 < 4) {
        queueFrontendCue(0x103);
        D_801DB0D0 = D_801DB0D0 + 1;
      } else {
        queueFrontendCue(0x107);
      }
      break;
    case 2:
      if (D_801DB0D0 != 0) {
        queueFrontendCue(0x103);
        D_801DB0D0 = D_801DB0D0 - 1;
      } else {
        queueFrontendCue(0x107);
      }
      break;
    case 3:
      D_801F294E = D_801F294E + 1;
      return 0;
    case 4:
      GAME_FRONT_PAD_STATE = GAME_FRONT_PAD_STATE | 0x800;
      break;
    default:
      queueFrontendCue(0x103);
      D_801DB080[D_801DB0D0] = *cell;
      if (D_801DB0D0 < 4) {
        D_801DB0D0 = D_801DB0D0 + 1;
      }
      break;
    }
  }

  if ((GAME_FRONT_PAD_STATE & 0x20) != 0 || (dirs & 0xA) != 0) {
    if (D_801DB0D0 < 4) {
      queueFrontendCue(0x101);
      D_801DB0D0 = D_801DB0D0 + 1;
    }
    return 0;
  }
  if ((GAME_FRONT_PAD_STATE & 0x80) != 0 || (dirs & 0x4) != 0 || (dirs & 0x1) != 0) {
    if (D_801DB0D0 != 0) {
      queueFrontendCue(0x101);
      D_801DB0D0 = D_801DB0D0 - 1;
    }
    return 0;
  }
  if ((GAME_FRONT_PAD_STATE & 0x10) != 0) {
    if (D_801DB0D0 != 0) {
      value = D_801DB080[D_801DB0D0];
      if (value == 0xFF || value == 0) {
        D_801DB0D0 = D_801DB0D0 - 1;
      }
    }
    queueFrontendCue(0x106);
    D_801DB080[D_801DB0D0] = 0xFF;
    return 0;
  }
  if ((GAME_FRONT_PAD_STATE & 0x800) != 0) {
    queueFrontendCue(0x104);
    count = 5;
    i = 4;
    while (i >= 0) {
      if (D_801DB080[i] != 0xFF) {
        break;
      }
      i--;
      count--;
    }
    if (count < 5) {
      i = 4;
      while (i >= 0) {
        if (D_801DB080[i] != 0xFF) {
          break;
        }
        D_801DB080[i] = 0;
        i--;
      }
    }
    D_801F294E = D_801F294E + 1;
    return 1;
  }
  return 0;
}
