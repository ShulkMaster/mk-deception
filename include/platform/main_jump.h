#ifndef PLATFORM_MAIN_JUMP_H
#define PLATFORM_MAIN_JUMP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef float (*MainProcEntryFn)(void);

void gamelogic_jump(int mode, MainProcEntryFn entry);

extern int jump_target_mode;

#ifdef __cplusplus
}
#endif

#endif
