#ifndef GAME_STORAGE_TYPES_H
#define GAME_STORAGE_TYPES_H

#include "game/plyrprofile.h"
#include "game/settings.h"

#define STORAGE_MAX_DEVICES 2

#ifdef VERSION_GQNE5D
#define STORAGE_MAX_SLOTS 7
#define STORAGE_DEVICE_STRIDE 0x28F0
#endif

#ifdef VERSION_SLUS_208_81
#define STORAGE_MAX_SLOTS 8
#define STORAGE_DEVICE_STRIDE 0x164B0
#endif

#define STORAGE_NAME_LEN 0xB
#define STORAGE_SETTINGS_SIZE 0x70
#define STORAGE_LOAD_SIZE 0x28B8
#define MEMCARD_SCAN_PID 0x300B

#define STORAGE_BLOCKS_REQUIRED 0x3A

#define STORAGE_STATUS_OK 0
#define STORAGE_STATUS_ABSENT 1
#define STORAGE_STATUS_NO_FILE 2
#define STORAGE_STATUS_ERROR_A 3
#define STORAGE_STATUS_ERROR_B 4
#define STORAGE_STATUS_FULL 5
#define STORAGE_STATUS_BROKEN_FILE 6
#define STORAGE_STATUS_UNFORMATTED 7
#define STORAGE_STATUS_8 8
#define STORAGE_STATUS_FORMAT_NEEDED 9
#define STORAGE_STATUS_10 10
#define STORAGE_STATUS_FORMAT_ALT 0xb

typedef struct StorageDevice {
    int status;
    unsigned int freeBlocks;
    int freeBytes;
    unsigned char profileCount;
    char name[STORAGE_NAME_LEN];
    int inUse[8];
    GameSettings settings;
    unsigned char settings_padA4[4];
    PlayerProfile profiles[STORAGE_MAX_SLOTS];
    unsigned char pad28E8[8];
} StorageDevice;

#endif
