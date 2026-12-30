#ifndef BOF3_BOSS_INDEXED_STEP_H
#define BOF3_BOSS_INDEXED_STEP_H

#define DEFINE_BOSS_INDEXED_STEP_INSTALLER(name, handlerType, row, handler, data, stateWork) \
  void name(void) { \
    u8 *work = battleCurrentEnemyWork; \
    FIELD_REF(void *, work, 0xECu) = (row); \
    FIELD_REF(handlerType, work, 0xE4u) = (handler); \
    FIELD_REF(void *, work, 0xE8u) = (data); \
    (stateWork)[1] = 2; \
    advanceFrontWorkSequence(); \
  }

#endif
