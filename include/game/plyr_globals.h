#ifndef GAME_PLYR_GLOBALS_H
#define GAME_PLYR_GLOBALS_H

#include "runtime/plyr_info.h"

#ifdef VERSION_GQNE5D
#define PLYR_CHARACTER_COUNT 0x2C
#endif

#ifdef VERSION_SLUS_208_81
#define PLYR_CHARACTER_COUNT 0x29
#endif

struct MkObj;

#ifdef __cplusplus
extern "C" {
#endif

extern GlobalPlayerEntry global_player_data[PLYR_CHARACTER_COUNT];

extern struct MkObj* plyr_obj;
extern struct MkObj* his_obj;

#ifdef __cplusplus
}
#endif

#endif
