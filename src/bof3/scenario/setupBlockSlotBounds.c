#include "bof3/bof3.h"

typedef struct ScenarioScena0700ScreenPair {
  u16 x;
  u16 y;
} ScenarioScena0700ScreenPair;

void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
s32 func_801786E8(void);
void func_80178818(void* arg0, void* arg1);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F90F4
 * @behavior Block setup pass for the shared 0x800E4C24 block handed in $a0. It
 * fills the 0x20-byte projection scratch through func_801AFE18, seeds the
 * block's three orientation words at 0x514 through 0x51C with 0, 0x1000 and
 * 0x1000 and hands that triple to func_80178818. It then walks the 0x20 rows of
 * the block at 0x80-unit angles: each row forms the row frame's sine and cosine
 * mixtures from the block halfword at 0x510, dots them with the 0x514..0x51C
 * triple, and writes a shade byte at 0x410 + row - 0x70 when the dot product is
 * zero or negative, otherwise the scaled func_801786E8 angle clamped to 0xFFF
 * and packed into ((angle & 0xF00) >> 5) + 7. It adds the frame-transformed row
 * offsets to the block words at 0, 4 and 8, projects the point through
 * func_801AFF04 into the row's screen pair at 0x10 + row * 4, and copies that
 * pair and the row shade byte into the seven following 0x80-byte-stride slots
 * (row + j * 0x20 byte cells). It returns a leftover register (ignored by its
 * callers) and keeps a 0x68-byte frame for $ra, $s0-$s4, the scratch, the point
 * triple and three saved products.
 * @status partial
 * @match 97.20
 * @residual Dot product lands in $v0 instead of $a0, and the pair/byte destination base additions order the block and constant additions differently from the original.
 */
void setupBlockSlotBounds(u8* block) {
  s32 d[3];
  s32 point[3];
  u8 scratch[0x20];
  s8 row;
  s8 j;
  u16 angle;
  s32 dot;
  s32 shade;
  s32 row4;

  func_801AFE18(scratch);
  *(s32*)(block + 0x514) = 0;
  *(s32*)(block + 0x518) = 0x1000;
  *(s32*)(block + 0x51C) = 0x1000;
  func_80178818(block + 0x514, block + 0x514);
  angle = 0;
  row = 0;
  do {
    d[0] = (mathSineFixed(*(u16*)(block + 0x510)) * mathCosineFixed(angle)) >> 12;
    d[1] = (mathSineFixed(*(u16*)(block + 0x510)) * mathSineFixed(angle)) >> 12;
    d[2] = mathCosineFixed(*(u16*)(block + 0x510));
    dot = *(s32*)(block + 0x514) * d[0] +
          *(s32*)(block + 0x518) * d[1] +
          *(s32*)(block + 0x51C) * d[2];
    if (dot <= 0) {
      *(block + row + 0x410) = 0x70;
    } else {
      shade = func_801786E8();
      if (shade >= 0x1000) {
        shade = 0xFFF;
      }
      *(block + row + 0x410) = (u8)(((shade & 0xF00) >> 5) + 7);
    }
    row4 = row * 4;
    point[0] = *(s32*)(block + 0) + (d[0] << 5);
    point[1] = *(s32*)(block + 4) + (d[1] << 5);
    point[2] = *(s32*)(block + 8) + (d[2] << 13);
    func_801AFF04(point, block + (row4 + 0x10));
    for (j = 1; j < 8; j++) {
      s32 pairOffset = j * 0x80 + 0x10;
      s32 byteOffset = j * 0x20 + 0x410;
      *(ScenarioScena0700ScreenPair*)(row4 + pairOffset + block) =
          *(ScenarioScena0700ScreenPair*)(block + (row4 + 0x10));
      *(block + byteOffset + row) = *(block + row + 0x410);
    }
    row++;
    angle += 0x80;
  } while (row < 0x20);
}
