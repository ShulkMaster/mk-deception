#ifndef GAME_PROFILE_UNLOCK_H
#define GAME_PROFILE_UNLOCK_H

typedef union ProfileUnlockBits64 {
    unsigned long long value;
    unsigned int words[2];
} ProfileUnlockBits64;

typedef struct ProfileUnlockSummary {
    ProfileUnlockBits64 cat1;
    ProfileUnlockBits64 cat2;
    ProfileUnlockBits64 cat3;
    unsigned int cat5;
    unsigned int pad1C;
    ProfileUnlockBits64 cat7;
    ProfileUnlockBits64 cat8;
    ProfileUnlockBits64 pz_chars;
    ProfileUnlockBits64 pz_bgnds;
} ProfileUnlockSummary;

extern ProfileUnlockSummary gp_data;

#endif
