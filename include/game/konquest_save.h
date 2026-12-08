#ifndef KONQUEST_SAVE_H
#define KONQUEST_SAVE_H

#include "dolphin/types.h"
#include "math/gxVect.h"
#include "game/konquest_time.h"

struct KonquestProfileSave {
    int profile_valid;
    int profile_serial;
    int portal_entry_pending;
    KonquestTime common_time;
    unsigned char flags_300[38];
    char pad4A[2];
    Vec monk_pos;
    float monk_angle;
    unsigned char hero_age;
    unsigned char active_region;
    unsigned char previous_region;
    unsigned char regions_dirty;
    unsigned char regions_loaded_mask;
    char pad61[3];
    int objective_index;
    int last_character_trained_with;
    unsigned char trained_characters[0x1C2];
    unsigned char konquest_bytes[0x18];
    unsigned char flags_200_a[25];
    unsigned char flags_200_b[25];
    unsigned char flags_200_c[25];
    unsigned char inventory_bits[0xDB];
};

RETAIL_LAYOUT_CHECK(KonquestProfileSaveSizeCheck,
    sizeof(struct KonquestProfileSave) == 0x36C);

extern struct KonquestProfileSave* p1_profile_konquest;
extern struct KonquestProfileSave* p2_profile_konquest;

extern int f_writing_konquest_profile;
extern struct KonquestRegionBuffer konq_region_data_buffer;

#ifdef VERSION_GQNE5D
#define KONQUEST_SAVE_MODE_EXIT 7
#define KONQUEST_SAVE_MODE_REGION_CHANGE 8
#endif
#ifdef VERSION_SLUS_208_81
#define KONQUEST_SAVE_MODE_EXIT 1
#define KONQUEST_SAVE_MODE_REGION_CHANGE 2
#endif

void profile_region_change(void);
int full_konquest_save_to_memcard(int region, int profile_valid, int arg);
void full_konquest_load_from_memcard(void);
int load_krd_buffer_from_memcard(int player, int arg);
int save_krd_buffer_to_memcard(int player, int arg);
int load_konq_memory_from_krd_buffer(void);
int save_konq_memory_to_krd_buffer(int region);
void save_konq_common_data_to_buffer(void);
int validate_region_buffer(int region);
void clear_region_buffer(void);

#endif
