#ifndef MKD_GAME_PZ_FATALITY_H
#define MKD_GAME_PZ_FATALITY_H

typedef struct Vec Vec;
typedef struct PuzzleFighterMove PuzzleFighterMove;

typedef float (*PuzzleFatalityProcessFn)(void);

typedef struct PuzzleAttackParameters {
    float frame;
    float blend_rate;
    float step;
    unsigned int voice_event;
    unsigned int whoosh_event;
    unsigned int transition;
    float weight;
    float desired_distance;
    float hit_distance;
    float end_frame;
    float reaction_frame;
    unsigned int walk_to_range;
    unsigned int ignore_distance;
    unsigned int reaction_mode;
    unsigned int has_followup;
} PuzzleAttackParameters;

float pz_fighter_ani_attack(
    float end_frame, int reaction, float reaction_frame,
    float hit_distance, unsigned int reaction_mode);

float pz_fighter_process_random_fatality_event(
    PuzzleFighterMove* move, PuzzleFatalityProcessFn reaction);
void cleanup_pz_fatality_stuff(void);

void pz_fighters_fatality_preround_event(void);
void pz_fighters_fatality_in_progress(void);
float r_pz_fighter_grinding(void);
int pz_fighter_check_fatality_random_event(void);
int pz_fighter_fatality_during_round_stuff_over(void);
void pz_fighters_fatality_prep_chores(void);
float r_pz_fighter_rx_get_to_point(void);
void pz_fighters_fatality_normal_fighting(int enabled);
void pz_fighters_fatality_round_over(void);
void pz_fighters_fatality_unload(void);
void pz_fighters_fatality_start(int victim, int attacker);
void pz_fighter_load_place_fatality_elements(unsigned int fatality);

void pz_fighter_get_grinder_post(int player, Vec* post);

float pz_fighter_attempt_push_into_grinder(void);

#endif
