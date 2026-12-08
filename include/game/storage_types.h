#ifndef GAME_STORAGE_TYPES_H
#define GAME_STORAGE_TYPES_H

#include "game/profile_unlock.h"
#include "game/settings.h"

#define STORAGE_MAX_DEVICES 2
#define STORAGE_MAX_SLOTS 7
#define STORAGE_DEVICE_STRIDE 0x28F0
#define STORAGE_PROFILE_SIZE 0x5C0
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

typedef struct StorageProfileSlot {
    char pad00[8];
    char name[STORAGE_NAME_LEN];
    unsigned char pin[6];
    unsigned char icon;
    unsigned char pad1A[2];
    int view_stats_early[3][2];
    int arcade_finishes;
    unsigned char pad38[0x40 - 0x38];
    int koins[6];
    unsigned char pad58[0x148 - 0x58];
    ProfileUnlockBits64 unlock_cat1;
    ProfileUnlockBits64 unlock_cat2;
    unsigned int unlock_cat3;
    unsigned int pad15C;
    ProfileUnlockBits64 unlock_cat4;
    unsigned int unlock_cat5;
    unsigned int unlock_cat6;
    ProfileUnlockBits64 unlock_cat7;
    ProfileUnlockBits64 unlock_cat8;
    ProfileUnlockBits64 unlock_cat9;
    unsigned int unlock_cat10;
    unsigned int pad18C;
    unsigned char pad190[0x4FC - 0x190];
    int view_stats_mid[3][2];
    int bg_team_valid;
    int bg_team[5];
    int view_stats_late[3][2];
    unsigned char pad544[0x5B4 - 0x544];
    int present;
    int idChecksum;
    unsigned char pad5BC[0x5C0 - 0x5BC];
} StorageProfileSlot;

typedef struct StorageDevice {
    int status;
    unsigned int freeBlocks;
    int freeBytes;
    unsigned char profileCount;
    char name[STORAGE_NAME_LEN];
    int inUse[STORAGE_MAX_SLOTS];
    int pad34;
    GameSettings settings;
    unsigned char settings_padA4[4];
    StorageProfileSlot profiles[STORAGE_MAX_SLOTS];
    unsigned char pad28E8[8];
} StorageDevice;

#endif
