#ifndef GAME_REACTIONS_H
#define GAME_REACTIONS_H

typedef struct MkObj MkObj;

int reaction_fetch_current_flags(int player);
int reaction_fetch_current_power_level(int player);
void reaction_xfer_him_nohit(int reaction);
float r_chest2_stumble(void);
void fight_fx_im_hit_with_breaker_flash(
    int player, MkObj* object, int bone, int use_bone, float y_offset);

#endif
