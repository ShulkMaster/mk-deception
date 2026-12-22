#ifndef GAME_PROFILE_UNLOCK_H
#define GAME_PROFILE_UNLOCK_H

typedef struct ProfileUnlockSummary {
    unsigned long long cat1;
    unsigned long long cat2;
    unsigned long long cat3;
    unsigned int cat5;
    unsigned int pad1C;
    unsigned long long cat7;
    unsigned long long cat8;
    unsigned long long pz_chars;
    unsigned long long pz_bgnds;
} ProfileUnlockSummary;

extern ProfileUnlockSummary gp_data;

#endif
