#ifndef GAME_PROFILE_CODE_H
#define GAME_PROFILE_CODE_H

#include "runtime/mk_struct.h"

typedef struct ProfileCodePdata {
    MkHdr hdr;
    int player;
    int port;
    int count;
    unsigned char code[6];
    char pad1A[2];
    int old_player_state;
} ProfileCodePdata;

typedef struct ProfileCodeKey {
    int switch_index;
    unsigned char value;
} ProfileCodeKey;

extern ProfileCodeKey pne_kode_data_table[12];

#endif
