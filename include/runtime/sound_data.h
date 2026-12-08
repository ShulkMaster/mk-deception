#ifndef RUNTIME_SOUND_DATA_H
#define RUNTIME_SOUND_DATA_H

typedef struct SoundEntry {
    int bank_index;
    int bank_sound_id;
    int track;
    int priority;
    float base_volume;
    unsigned char subgroup;
    unsigned char pad15[3];
    int play_flags;
} SoundEntry;

typedef struct SoundSubgroupVolume {
    float volume;
    unsigned char setting_index;
} SoundSubgroupVolume;

typedef struct RandomSoundRequest {
    int* sounds;
    int count;
    unsigned char previous;
} RandomSoundRequest;

extern SoundEntry mk_sound_table[7180];
extern SoundSubgroupVolume subgroup_volume[12];
extern RandomSoundRequest random_sound_request[181];
extern float game_volume;

#endif
