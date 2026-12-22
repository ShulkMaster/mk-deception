#ifndef MKD_GAME_PFXSCRIPT_API_H
#define MKD_GAME_PFXSCRIPT_API_H

#ifdef __cplusplus
extern "C" {
#endif

int load_effect_bank(char* name);

void fx_set(int handle, int field, float value);
int fx_next_emitter(int handle);
int emitter_id_from_handle(int handle);
void fx_restart_emit(int handle);
void fx_pause_emit(int handle);
void fx_resume_emit(int handle);
void reset_effect(const char* name);
void fx_set_render_priority(int handle, int priority);
void fx_set_param_v3(int handle, int parameter,
                     float x, float y, float z);

#ifdef __cplusplus
}
#endif

#endif
