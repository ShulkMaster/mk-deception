#ifndef RUNTIME_ANIM_TRANSITION_H
#define RUNTIME_ANIM_TRANSITION_H

typedef struct AnimPdata AnimPdata;
typedef struct AnimScript AnimScript;

#ifdef __cplusplus
extern "C" {
#endif

void transition_to_anim_script(
    AnimPdata* anim, AnimScript* script, unsigned int flags, float transition_frames);

#ifdef __cplusplus
}
#endif

#endif
