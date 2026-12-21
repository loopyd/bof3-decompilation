#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Resident helpers this overlay calls, declared the way its siblings declare
 * them: func_801AFE18 fills the 0x20-byte projection scratch, func_801AFF04
 * projects the three-word point handed as arg0 into the screen pair written at
 * arg1, stampPrimitiveHeader stamps the LINE_G2 packet at the address it is handed,
 * and mathSineFixed/mathCosineFixed are the rotation pair whose products the
 * direction components here shift down eight. */
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void stampPrimitiveHeader(void* arg0); /* @source 0x8017AA94 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
/* Shared main-RAM player position triple the projected base point is built
 * from: its three words are the anchor the two record extents are added to.
 * @source 0x80145EC4 @kind data */
extern s32 sharedPositionXState[];

/* @source 0x801F88FC
 * @behavior Emits four semi-transparent Gouraud lines as one rotated cross
 * around the shared player position. The prologue arms the emitter the way
 * this overlay's drawing entry points do: GetTPage(0, 1, 0x3C0, 0) yields the
 * texture page, SetDrawMode installs it on the packet published at
 * g_PrimCursor with dfe 0 and dtd 1, and appendRenderPrim queues the 0xC-byte
 * DR_MODE under OT slot 1. It then derives the running direction from the
 * signed record halfwords at +0x2 and +0x4: the first product of
 * mathSineFixed(+0x2) with mathCosineFixed(+0x4) shifted down eight is the x
 * component, the same mathSineFixed(+0x2) with mathSineFixed(+0x4) is the y
 * component and mathCosineFixed(+0x2) shifted up four is the z component, and
 * func_801AFE18 fills the 0x20-byte projection scratch in the same 0x80-byte
 * frame. The four passes then each reload g_PrimCursor, stamp that packet with
 * stampPrimitiveHeader, mark it semi-transparent, and fill one 0x14-byte LINE_G2: the
 * signed product of record halfword 0x0 with halfword 0x6 shifted up eight and
 * down sixteen again scales the direction for the first endpoint (the three
 * scaled components added to the sharedPositionXState triple, projected into x0/y0 at
 * +0x08) and the same with halfword 0x8 for the second endpoint (x1/y1 at
 * +0x10), while the record bytes at +0xA/+0xB/+0xC scaled by that same
 * halfword through a shift down eight fill the first triplet at +0x4 and the
 * second at +0xC. appendRenderPrim links each finished packet under OT slot 1
 * at its 0x14-byte size, the direction is rotated a quarter turn by swapping
 * the x and y components with a negated copy, and the wrapped signed pass
 * counter runs to four. Takes the record pointer the overlay's shrink handlers
 * hand over as work plus 0x0C and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatedGouraudLines(u8* arg0) {
  LINE_G2* line;
  VECTOR point;
  VECTOR dir;
  VECTOR prev;
  u8 scratch[0x20];
  s32 scale;
  s8 i;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  appendRenderPrim(1, 0xC);
  i = 0;
  dir.vx = (mathSineFixed(*(s16*)(arg0 + 2)) *
      mathCosineFixed(*(s16*)(arg0 + 4))) >> 8;
  dir.vy = (mathSineFixed(*(s16*)(arg0 + 2)) *
      mathSineFixed(*(s16*)(arg0 + 4))) >> 8;
  dir.vz = mathCosineFixed(*(s16*)(arg0 + 2)) << 4;
  func_801AFE18(scratch);
  do {
    line = (LINE_G2*)g_PrimCursor;
    stampPrimitiveHeader(line);
    SetSemiTrans(line, 1);
    scale = (*(s16*)(arg0 + 0) * *(s16*)(arg0 + 6)) << 8;
    scale >>= 16;
    point.vx = sharedPositionXState[0] + ((scale * dir.vx) >> 8);
    point.vy = sharedPositionXState[1] + ((scale * dir.vy) >> 8);
    point.vz = sharedPositionXState[2] + scale * dir.vz;
    func_801AFF04(&point, &line->x0);
    line->r0 = (*(s16*)(arg0 + 6) * arg0[0xA]) >> 8;
    line->g0 = (*(s16*)(arg0 + 6) * arg0[0xB]) >> 8;
    line->b0 = (*(s16*)(arg0 + 6) * arg0[0xC]) >> 8;
    scale = (*(s16*)(arg0 + 0) * *(s16*)(arg0 + 8)) << 8;
    scale >>= 16;
    point.vx = sharedPositionXState[0] + ((scale * dir.vx) >> 8);
    point.vy = sharedPositionXState[1] + ((scale * dir.vy) >> 8);
    point.vz = sharedPositionXState[2] + scale * dir.vz;
    func_801AFF04(&point, &line->x1);
    line->r1 = (*(s16*)(arg0 + 8) * arg0[0xA]) >> 8;
    line->g1 = (*(s16*)(arg0 + 8) * arg0[0xB]) >> 8;
    line->b1 = (*(s16*)(arg0 + 8) * arg0[0xC]) >> 8;
    appendRenderPrim(1, 0x14);
    i++;
    prev = dir;
    dir.vx = -prev.vy;
    dir.vy = prev.vx;
  } while (i < 4);
}
