#include "bof3/ui/game00_internal.h"

/* @behavior Copies coordinate pairs into per-record slots and publishes selected slot position delta.
 * @source 0x801BF8E0
 * @status partial
 * @match 41.32
 * @residual Source keeps inline record-slot expressions; division expansion pending the owning --expand-div profile entry.
 */
void updateSelectedWorkPosition(void) {
  s32 i;
  s32 off8;
  s32 offset;
  s32 dx;
  s32 dy;
  s32 sample;
  u32 dist;

  for (i = 0, off8 = 0, offset = 0; i < D_80146254; i++, off8 += 8, offset += 0x140) {
    *(u32*)((u8*)&D_80145EC4 + offset) = *(u32*)((u8*)&D_80143F2C + off8);
    *(u32*)((u8*)&D_80145EC8 + offset) = *(u32*)((u8*)&D_80143F30 + off8);
  }
  for (i = 0, offset = 0; i < D_80146254; i++, offset += 0x140) {
    if (workRecordField79Table[offset] == D_80144F5A[0]) {
      break;
    }
  }
  if ((D_80146325 & 2) == 0) {
    D_8014932E = 0x20;
    dist = *(u32*)((u8*)&D_80145EC4 + i * 0x140);
    dx = D_80149308 - dist;
    D_80149308 = dist;
    if (dx < 0) {
      dx = -dx;
    }
    dist = *(u32*)((u8*)&D_80145EC8 + i * 0x140);
    dy = D_8014930C - dist;
    if (dy < 0) {
      dy = -dy;
    }
    D_8014930C = dist;
    dist = dx;
    if ((s32)dist < dy) {
      dist = dy;
    }
    sample = sampleMapHeight(D_80149308, D_8014930C);
    dist >>= 13;
    if ((u8)dist == 0) {
      D_80149330 = 0;
    } else {
      D_80149330 = (s16)(sample - D_80149318) / (u8)dist;
    }
  }
}
