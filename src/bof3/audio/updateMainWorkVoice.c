#include "bof3/core/slus_internal.h"

typedef struct MainWorkVoiceState {
  u8  flags;
  u8  pad_01[0x2D];
  s16 field2E;
  s16 field30;
  u8  pad_32[2];
  s32 field34;
  s32 field38;
  u8  pad_3C[0x34];
  s32 field70;
} MainWorkVoiceState;

typedef struct VoiceUpdate {
  u32 key_mask;
  u32 mode;
  s16 first;
  s16 second;
  u8  pad_0C[0x44];
} VoiceUpdate;

#define MAIN_WORK ((MainWorkVoiceState*)g_game_work)

extern s32 SpuGetKeyStatus(u32 key);
extern u32 func_801785BC(s32 value); /* @source 0x801785BC */
extern void func_801691D4(VoiceUpdate* update); /* @source 0x801691D4 */

extern u8  D_80144951; /* @source 0x80144951 @kind unknown */
extern u16 D_8014625A; /* @source 0x8014625A @kind unknown */
extern s32 renderPairXState; /* @source 0x80149308 @kind data */
extern s32 D_8014930C; /* @source 0x8014930C @kind data */

/* @behavior updates the active main work record's voice parameters from the
 * SPU-key mask and work fields, selecting either the 0x30 volume mapping or the
 * distance-based mapping derived from the work position words, splitting the
 * resulting level between two channels from the 0x2E pan halfword when the
 * stereo flag is clear, then refreshing the four packed SPU voice status fields
 * at work word 0x70 and publishing the key mask and channel levels through the
 * shared voice update service. When all four status fields are already clear it
 * removes the queued work flag and clears those fields instead.
 * @source 0x80161454
 * @status exact
 * @match 100.00
 * @residual none
 */
void updateMainWorkVoice(void) {
  s16 level;
  s16 other;
  u32 key_mask;
  u8  shift;
  VoiceUpdate update;

  key_mask = 0;

  if ((D_8014625A & 0x1000) != 0) {
    MainWorkVoiceState* work;
    s32 field30;

    work = (MainWorkVoiceState*)g_game_work;
    field30 = work->field30;
    level = (s16)((field30 + 0x40) * 44);
    if (field30 < -0x40) {
      level = 0;
    }
    if (field30 >= 0x131) {
      level = 0x3FFF;
    }
    other = level;
    if (D_80144951 == 0) {
      s32 pan;
      u8  pan_level;

      pan = work->field2E;
      pan_level = (u8)((pan + 0x28) / 4);
      if (pan < -0x28) {
        pan_level = 0;
      }
      if (pan >= 0x169) {
        pan_level = 0x64;
      }
      other = (s16)((s32)other * pan_level / 100);
      level = (s16)((s32)level * (0x64 - pan_level) / 100);
    }
  } else {
    s32 dx;
    s32 dy;
    u32 scaled;

    dx = (MAIN_WORK->field34 - renderPairXState) >> 12;
    dy = (MAIN_WORK->field38 - D_8014930C) >> 12;
    scaled = (func_801785BC(dx * dx + dy * dy) >> 4) * 10;
    if (scaled >= 0x37FF) {
      other = 0;
      level = 0;
    } else {
      other = (s16)(0x37FF - scaled);
      level = other;
    }
    if (D_80144951 == 0) {
      s32 pan;

      pan = MAIN_WORK->field2E - 0xA0;
      if (pan < 0) {
        s32 delta;
        s32 abs_pan;

        delta = pan * other / 480;
        if (delta < 0) {
          delta = -delta;
        }
        if (delta < other) {
          abs_pan = __builtin_abs(pan);
          other = (s16)(other - abs_pan * other / 480);
        } else {
          other = 0;
        }
      } else {
        s32 delta;

        delta = pan * level / 480;
        if (delta < level) {
          level = (s16)(level - delta);
        } else {
          level = 0;
        }
      }
    }
  }

  if ((MAIN_WORK->field70 & 0x0FFFFF00) == 0x0FFFFF00) {
    MAIN_WORK->flags &= 0xF7;
    MAIN_WORK->field70 &= 0xF00000FF;
  } else {
    shift = 8;
    do {
      u8 status;
      u32 bit;

      status = (MAIN_WORK->field70 >> shift) & 0x1F;
      if ((status & 0x1F) != 0x1F) {
        bit = 1 << status;
        if (SpuGetKeyStatus(bit) == 0) {
          MAIN_WORK->field70 |= 0x1Fu << shift;
        } else {
          key_mask |= bit;
        }
      }
      shift += 5;
    } while (shift < 0x18);
    update.key_mask = key_mask;
    update.mode = 3;
    update.first = level;
    update.second = other;
    func_801691D4(&update);
  }
}
