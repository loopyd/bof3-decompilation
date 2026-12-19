#ifndef BOF3_BOSS_BOSS05516_STEPS_H
#define BOF3_BOSS_BOSS05516_STEPS_H

/* copy is a simple local; source, entry, ready and update name the step inputs. */
#define BOSS055_APPLY_TEMPLATE_STEP(copy, source, entry, ready, update) \
    do { \
        (copy) = (source); \
        applyMainLookupRecord((entry)); \
        g_battle_work[0x48] = 0; \
        g_battle_work[0x24] = 0; \
        FIELD_REF(s32, g_battle_work, 0x3C) = 0; \
        selectActiveWorkSequence((copy).bytes[D_801463BE]); \
        (ready)(); \
        (update)(); \
        refreshPositionModeScale(); \
        g_battle_work[2]++; \
    } while (0)

#endif
