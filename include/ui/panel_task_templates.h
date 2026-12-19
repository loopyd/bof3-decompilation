/* Compile-time panel function templates.
 *
 * Each macro below emits one complete panel wrapper, so include this header from
 * the target source that owns the wrapper and nothing else. The target header
 * must already define the panel root alias panelTaskRoot and, for PANEL_ICON_PRIM,
 * the primitive cursor and draw helpers; the templates never name a target.
 */

#ifndef UI_PANEL_TASK_TEMPLATES_H
#define UI_PANEL_TASK_TEMPLATES_H

#include "ui/panel_task.h"

#define PANEL_ADVANCE_X(func, limit)                                           \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    u16        next_x;                                                         \
    task_root = panelTaskRoot;                                                    \
    next_x = (u16)(task_root->x + 32u);                                        \
    task_root->x = next_x;                                                     \
    if ((s16)next_x >= (limit) + 1) {                                          \
      task_root->x = (limit);                                                  \
      task_root->state = 0u;                                                   \
    }                                                                          \
  }

#define PANEL_RETREAT_X(func, min)                                             \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    s16        next_x;                                                         \
    task_root = panelTaskRoot;                                                    \
    next_x = (s16)((s32)task_root->x - 0x20);                                  \
    task_root->x = (u16)next_x;                                                \
    if (next_x < (min)) {                                                      \
      next_x = (min);                                                          \
      task_root->x = (u16)next_x;                                              \
      task_root->state = 0u;                                                   \
    }                                                                          \
  }

#define PANEL_APPLY_POSITION(func)                                             \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    task_root = panelTaskRoot;                                                    \
    drawCursorMarker(task_root->x, task_root->field_06, 0);                       \
  }

#define PANEL_RETREAT_X_CLAMP(func, limit)                                     \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    u16        next_val;                                                       \
    task_root = panelTaskRoot;                                                    \
    next_val = (u16)(task_root->x - 0x20);                                     \
    task_root->x = next_val;                                                   \
    if ((s16)next_val < (limit)) {                                             \
      task_root->x = (limit);                                                  \
      task_root->state = 0;                                                    \
    }                                                                          \
  }

#define PANEL_ADVANCE_FIELD6(func, limit)                                      \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    u16        next_val;                                                       \
    task_root = panelTaskRoot;                                                    \
    next_val = (u16)(task_root->field_06 + 0x10);                              \
    task_root->field_06 = next_val;                                            \
    if ((s16)next_val >= (limit) + 1) {                                        \
      task_root->field_06 = (limit);                                           \
      task_root->state = 0;                                                    \
    }                                                                          \
  }

#define PANEL_RETREAT_FIELD6(func, step, min)                                  \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    s16        next_val;                                                       \
    task_root = panelTaskRoot;                                                    \
    next_val = (s16)(task_root->field_06 - (step));                            \
    task_root->field_06 = (u16)next_val;                                       \
    if (next_val < (min)) {                                                    \
      next_val = (min);                                                        \
      task_root->field_06 = (u16)next_val;                                     \
      task_root->state = 0;                                                    \
    }                                                                          \
  }

/* Two field-six forms that no other template reproduces byte-for-byte: the
 * single-expression advance folds the store into the comparison, and the retreat
 * reaches its floor through an inverted test. Rewriting either into its nearest
 * template changes the generated comparison, so they stay separate. */
#define PANEL_ADVANCE_FIELD6_ONCE(func, limit)                                 \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    task_root = panelTaskRoot;                                                    \
    if ((s16)(*(u16*)((u8*)task_root + 6) =                                    \
                  (u16)(*(u16*)((u8*)task_root + 6) + 0x10)) >=                \
        (limit) + 1) {                                                         \
      *(u16*)((u8*)task_root + 6) = (limit);                                   \
      task_root->state = 0;                                                    \
    }                                                                          \
  }

#define PANEL_RETREAT_FIELD6_FLOOR(func, step, min)                            \
  void func(void) {                                                            \
    PanelTask* task_root;                                                      \
    u16        next_val;                                                       \
    task_root = panelTaskRoot;                                                    \
    next_val = (u16)((*(u16*)((u8*)task_root + 6)) - (step));                  \
    *(u16*)((u8*)task_root + 6) = next_val;                                    \
    if ((s16)next_val >= (min) + 1) {                                          \
      *(s16*)((u8*)task_root + 6) = (min);                                     \
      task_root->state = 0;                                                    \
    }                                                                          \
  }

#define PANEL_ICON_PRIM(func)                                                  \
  void func(s16 arg0, s16 arg1, s32 arg2, s32 arg3, u16 arg4, u8 arg5) {       \
    IconPrim* icon;                                                            \
    icon = (IconPrim*)g_PrimCursor;                                            \
    SetSprt8((SPRT_8*)icon);                                                   \
    icon->unk_08 = arg0;                                                       \
    icon->unk_0A = arg1;                                                       \
    icon->unk_0C = (s8)(arg2 * 8);                                             \
    icon->unk_0D = (s8)(arg3 * 8);                                             \
    icon->unk_0E = arg4;                                                       \
    icon->unk_06 = arg5;                                                       \
    icon->unk_05 = arg5;                                                       \
    icon->unk_04 = arg5;                                                       \
    SetSemiTrans(icon, 0);                                                     \
    appendRenderPrim(1, 0x10);                                                    \
  }

#endif /* UI_PANEL_TASK_TEMPLATES_H */
