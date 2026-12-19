#include "bof3/bof3.h"

#include <rand.h>

/* Motion record handed to this projector by the integrator 0x801F34B8. Its
 * position halfwords at 0x00, 0x02 and 0x04 are added to the transformed
 * corners, and its rotation halfword triplet at 0x10, 0x12 and 0x14 is
 * reseeded from masked rand() samples on every call. */
typedef struct ProjectQuadCornersMotion {
  u16 x;
  u16 y;
  u16 z;
  u16 unk_06;
  u16 vx;
  u16 vy;
  u16 vz;
  u16 unk_0e;
  s16 rx;
  s16 ry;
  s16 rz;
  s16 unk_16;
} ProjectQuadCornersMotion;

/* @source 0x801F3588
 * @behavior Overlay quad-corner projector called by the motion integrator
 *           0x801F34B8 with the centred target quad, the source quad to write
 *           back and the motion record. It reseeds the motion record's three
 *           rotation halfwords at +0x10, +0x12 and +0x14 from rand() masked
 *           with 0xFC0, builds a rotation matrix with RotMatrix from those
 *           halfwords, zeroes the matrix translation words, and publishes it
 *           through SetTransMatrix and SetRotMatrix. It then walks the four
 *           6-byte corners of the target quad starting at halfword +0x02 (the
 *           quad's leading halfword is skipped) and for every corner loads its
 *           x, y and z halfwords into a source vector, runs RotTrans under the
 *           installed matrix, and stores the transformed x, y and z words
 *           plus the matching motion-record position halfword at +0x00, +0x02
 *           and +0x04 into the destination quad's x, y and z halfwords. The
 *           walk is bottom-tested against a byte-width counter below 4; it
 *           returns nothing and keeps a 0x68-byte frame: the 0x20-byte matrix
 *           at +0x10, the 8-byte source vector at +0x30, the 16-byte projected
 *           vector at +0x38, the flag word at +0x48 and $s0 to $s3 plus $ra at
 *           +0x50..+0x60.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * First-seed shape: written from the original bytes with the matrix and
 * RotTrans statement order of the shape sibling seedRotationMatrix at
 * 0x801F3708 in emi/world00/area024/14; declaring the three pointer operands
 * as function parameters gave the original saved-register assignment and
 * matched on the following gate.
 */
void projectQuadCorners(u16* src, u16* dst, ProjectQuadCornersMotion* motion) {
  MATRIX                  matrix;
  SVECTOR                 vertex;
  VECTOR                  projected;
  long                    flag;
  u8                      i;

  motion->rx = rand() & 0xFC0;
  motion->ry = rand() & 0xFC0;
  motion->rz = rand() & 0xFC0;
  RotMatrix((SVECTOR*)&motion->rx, &matrix);
  matrix.t[0] = 0;
  matrix.t[1] = 0;
  matrix.t[2] = 0;
  SetTransMatrix(&matrix);
  SetRotMatrix(&matrix);
  src += 1;
  dst += 1;
  i = 0u;
  do {
    vertex.vx = *src++;
    vertex.vy = *src++;
    vertex.vz = *src++;
    RotTrans(&vertex, &projected, &flag);
    *dst++ = (u16)(motion->x + projected.vx);
    *dst++ = (u16)(motion->y + projected.vy);
    *dst++ = (u16)(motion->z + projected.vz);
    i += 1u;
  } while (i < 4u);
}
