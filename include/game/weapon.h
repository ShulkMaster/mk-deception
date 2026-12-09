#ifndef GAME_WEAPON_H
#define GAME_WEAPON_H

typedef struct PlyrInfo PlyrInfo;
typedef struct MkObj MkObj;
typedef struct WeaponDefinition WeaponDefinition;
typedef struct PlyrPdata PlyrPdata;
typedef struct PlyrMirrorSlots PlyrMirrorSlots;
typedef struct WeaponCollisionDef WeaponCollisionDef;

void init_weapon_trails(void);
void reload_fan(struct PlyrPdata* player);
void unimpale_victim(struct PlyrPdata* victim);
void plyr_aux_weapon_release(struct PlyrPdata* player);
void plyr_aux_weapon_grab(struct PlyrPdata* player, MkObj* item);
void plyr_weapon2_grab(struct PlyrPdata* player, MkObj* item);
void plyr_weapon_grab(struct PlyrPdata* player, MkObj* item);
void plyr_weapon_show(
    struct PlyrPdata* player, int show_aux, struct PlyrMirrorSlots* slots);
void plyr_weapon_hide(
    struct PlyrPdata* player, int show_aux, struct PlyrMirrorSlots* slots);

MkObj* load_weapon(WeaponDefinition* definition, MkObj* player_object);
MkObj* load_weapon_reflection(
    WeaponDefinition* definition, MkObj* player_object);

MkObj* clone_my_weapon(
    WeaponDefinition* definition, PlyrInfo* source);
void clone_weapon_to_secondary(
    WeaponDefinition* definition, PlyrInfo* source);

void player_impale(MkObj* source, MkObj* target);
extern MkObj* load_weapon_from_slot(WeaponDefinition* definition, int slot);
void mks_start_goro_xtra_weapons(void);
extern MkObj* load_bgnd_weapon_reflection(WeaponDefinition* definition);

MkObj* plyr_weapon2_release(PlyrPdata* player);
MkObj* plyr_weapon_release(PlyrPdata* player);

void plyr_weapon_trail_hide(PlyrMirrorSlots* slots);

void plyr_weapon_trail_show(PlyrMirrorSlots* slots);
void plyr_match_weapon_flip_to_obj_flip(PlyrPdata* player);
void mkobj_update_weapon_trail(struct MkHdr* hdr);
void plyr_weapon3_grab(PlyrPdata* player, MkObj* item);
void plyr_weapon4_grab(PlyrPdata* player, MkObj* item);
void get_weapon_collision_def(MkObj* object, WeaponCollisionDef* collision);

#endif
