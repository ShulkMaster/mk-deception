#ifndef RUNTIME_SOUND_H
#define RUNTIME_SOUND_H

#include "msl/msl_types.h"
#include "game/plyr_sound.h"

#ifdef __cplusplus
extern "C" {
#endif
extern _mslSystem* msi;
extern MslSoundHandle bgnd_music_ptr1;
extern MslSoundHandle bgnd_music_ptr2;
extern int sounds_muted;

void finish_music(void);

void snd_major_hit_voice(void);
void dk_voice_call(int voice_group, unsigned int cooldown_ticks);
MslSoundHandle pan_vol_pitch_snd_req(int sound_id, float pan, float volume, float pitch);
MslSoundHandle random_foot(int group);
MslSoundHandle pan_vol_pitch_random_hit(int group, float pan, float volume, float pitch);

void select_fighter_voice_in_bank(int player, int alternate_voice);

MslSoundHandle snd_req(int sound_id);
MslSoundHandle pan_snd_req(int sound_id, float pan);
MslSoundHandle snd_req_vol(int sound_id, float volume);
MslSoundHandle random_snd_req(int group);
MslSoundHandle pan_vol_pitch_random_snd_req(int group, float pan, float volume, float pitch);
MslSoundHandle random_hit(int group);
void snd_req_delay(int sound_id, int delay);
void random_snd_req_delay(int group, int delay);
MslSoundHandle pan_vol_snd_req(int sound_id, float pan, float volume);
MslSoundHandle plyr_snd_req(int sound_offset);
void snd_stop_all(void);
void snd_stop(MslSoundHandle handle);
void stop_tunes(void);
void duck_sounds(float volume);
void end_music(void);
MslSoundHandle random_voice(int group);
void set_snd_vol(MslSoundHandle handle, int sound_id, float volume);
int init_sounds(void);
void setup_sound_banks(int load_mode);
void wait_for_sound_banks_to_load(void);
void wait_for_a_sound_bank_to_load(int bank);
void start_tunes(void);
void pause_all_game_sounds(void);
void unpause_all_game_sounds(void);
void mute_all_game_sounds(void);
void unmute_all_game_sounds(void);
float snd_get_game_vol(void);
void snd_set_game_vol(float volume);
void unload_pz_fighter_fatality_banks(void);
void load_pz_fighter_fatality_bank(int bank);
void snd_death_voice(void);

#ifdef __cplusplus
}
#endif

#endif
