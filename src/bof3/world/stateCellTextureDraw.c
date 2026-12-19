#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell of the overlay run.
 * @source 0x1F800044 @kind data */
extern u16 *scratchpadWorkRecord;

/* Shared mode byte the handler publishes before advancing the work record
 * state byte. The sibling handlers of this overlay family write 2 through it.
 * @source 0x80149333 @kind data */
extern u8 D_80149333;

/* Resident map block of the main executable: the body materialises the block
 * base at 0x80104000 as a pointer and reads the row stride from that byte,
 * the bound byte at 0x80104001 and the halfword bias at 0x80104002.
 * @source 0x80104001 @kind data */
extern u8 mapHeightState;
/* @source 0x80104002 @kind data */
extern u16 D_80104002;

/* Shared texture-record table of the main executable whose 0x50-byte record
 * entries the cell-record resolver indexes.
 * @source 0x8012D880 @kind table */
extern u8 D_8012D880[];

/* Per-cell cache halfwords of the shared texture-record table, one table for
 * each of the two work-record route bytes 0 and nonzero. Each cell is
 * addressed at record * 0x50 bytes.
 * @source 0x8012D8C6 @kind data */
extern volatile u8 D_8012D8C6[];
/* @source 0x8012D8CE @kind data */
extern volatile u8 D_8012D8CE[];

/* Shared cell-record resolver and texture attacher of the main executable,
 * both outside this payload, so this target's generated undefined function
 * map binds their addresses. */
s32 func_801558F0(s32 x, s32 y);
s32 func_8015456C(void);
void func_80155560(u32 command, void *state, s32 mode);

/* Overlay draw routine of this payload, reached through the local call. */
/* @source 0x801F3950 */
extern void renderShapeQuadStrip(s32 arg0, s32 arg1);

/* @source 0x801F35B0
 * @behavior Overlay step handler: entry 9 of the twelve-entry handler run
 *           based at 0x801F47C4, the table this target's exact dispatcher
 *           callDrawStepTable indexes with the work record state byte at
 *           +0x02, so no jal reaches this body. It loops two iterations. On
 *           each it reads the scratchpad work pointer at 0x1F800044, takes the
 *           signed halfwords at +0x36 and +0x3A, and shifts the column by the
 *           work byte at +0x08 plus the iteration index only when that byte
 *           is zero, while shifting the row by the iteration index times that
 *           byte or by one when it is zero. It reads the resident map stride
 *           at 0x80104000, bound byte 0x80104001 and bias halfword 0x80104002,
 *           resolves the textured cell through 0x801558F0, and selects the
 *           cache table 0x8012D8C6 when the work byte +0x08 is nonzero or
 *           0x8012D8CE when it is zero. When the selected halfword at the
 *           record's 0x50-byte stride is zero it calls 0x8015456C, stores that
 *           answer there and attaches the texture through 0x80155560 with the
 *           command word at offset four of the computed map entry, the
 *           0x8012D880 0x50-byte record selected by the masked answer and mode
 *           2. After both iterations it stores 2 into the shared mode byte
 *           0x80149333, increments the work record state byte at +0x02 through
 *           a reloaded pointer, reloads the pointer once more and calls the
 *           overlay draw routine 0x801F3950 with the work byte at +0x08 and
 *           the signed halfword at +0x3E. Takes no arguments and returns
 *           nothing; the 0x28-byte frame keeps ra and the four saved registers.
 *
 *           Name evidence: the body resolves the shape cell record through
 *           0x801558F0, attaches its texture through 0x80155560 and then hands
 *           the work record to the overlay draw routine, matching the
 *           clearShapeCellTexture cell-texture family of this world overlay
 *           set; this handler is the state-byte +0x02 step that follows
 *           stateRampRaiseDraw and precedes updatePositionPairCue.
 * @status partial
 * @match 90.91
 * @residual Row-offset register allocation and schedule at the row branch:
 *           the original keeps the product in v0 before the map loads while
 *           this seed allocates a2 and sinks the add after the map mult, plus
 *           the post-loop work pointer loads use a1 where the original uses
 *           v1. All branch bodies, table forms and calls otherwise agree.
 */
void stateCellTextureDraw(void) {
  s32 rowStep;
  u8 *mapWork;
  u16 *work;
  u16 *tailWork;
  u32 areaBase;
  u32 biasBase;
  u32 cellOffset;
  u32 *entry;
  s32 record;
  s32 col;
  s32 row;
  s32 i;

  for (i = 0; i < 2; i++) {
    work = scratchpadWorkRecord;
    col = FIELD_REF(s16, work, 0x36) + ((u8 *)work)[8];
    if (((u8 *)work)[8] == 0) {
      col += i;
    }
    row = FIELD_REF(s16, work, 0x3A);
    rowStep = i * ((u8 *)work)[8];
    if (((u8 *)work)[8] == 0) {
      rowStep += 1;
    }
    row += rowStep;
    mapWork = PSX_PTR(u8, 0x80104000);
    biasBase = D_80104002 * 4;
    areaBase = ((mapWork[0] * mapHeightState + 1) >> 1) * 4 + (u32)mapWork;
    cellOffset = col * 2 + (biasBase + row * mapWork[0] * 2);
    biasBase += areaBase;
    entry = (u32 *)(biasBase + PSX_REF(u16, cellOffset + (u32)mapWork) * 4);
    record = func_801558F0(col, row);
    if (((u8 *)scratchpadWorkRecord)[8] != 0) {
      {
        s32 cellOffset;
        u16 id;

        cellOffset = record * 0x50;
        if (*(u16 *)(D_8012D8C6 + cellOffset) == 0) {
          id = func_8015456C();
          *(u16 *)(D_8012D8C6 + cellOffset) = id;
          func_80155560(entry[1], D_8012D880 + (u32)id * 0x50u, 2);
        }
      }
    } else {
      {
        s32 cellOffset;
        u16 id;

        cellOffset = record * 0x50;
        if (*(u16 *)(D_8012D8CE + cellOffset) == 0) {
          id = func_8015456C();
          *(u16 *)(D_8012D8CE + cellOffset) = id;
          func_80155560(entry[1], D_8012D880 + (u32)id * 0x50u, 2);
        }
      }
    }
  }
  work = scratchpadWorkRecord;
  D_80149333 = 2;
  ((u8 *)work)[2] = ((u8 *)work)[2] + 1;
  tailWork = scratchpadWorkRecord;
  renderShapeQuadStrip(((u8 *)tailWork)[8], FIELD_REF(s16, tailWork, 0x3E));
}
