#ifndef MW_SCREEN_ENGINE_GLUE_H
#define MW_SCREEN_ENGINE_GLUE_H

#include "dolphin/types.h"
#include "runtime/mk_struct.h"

#define SCREEN_ENGINE_PID 0x9011
#define SCREEN_ENGINE_CTRL_PID 0x901F

#define SE_ACT_SET_TARGET_GAME_MODE 0x1389

typedef struct PausedStudioEvent {
    unsigned int event;
    int flags;
} PausedStudioEvent;

#include "libmkparticle/pfxfont.h"

typedef struct ScreenFontCacheRow {
    char* name;
    int unloadId;
    PfxFontSlot font;
} ScreenFontCacheRow;

typedef struct ScreenCtrlPdata {
    MkHdr hdr;
    int port;
    int field0C;
    int field10;
    int field14;
    int field18;
} ScreenCtrlPdata;

RETAIL_LAYOUT_CHECK(ScreenCtrlPdataSizeCheck, sizeof(ScreenCtrlPdata) == 0x1C);

#ifdef __cplusplus
extern "C" {
#endif

void init_screen_engine(void);
void pause_screen_engine(int paused);
void wait_for_screen_close(void);
void preload_screen_data(const char* name, int slot);
void load_screen(const char* name, int slot, MkHdr* share_pdata, int unload_slot);
int broadcast_screen_studio_event(int event, int flag);
void screen_engine_process_events(void);
void fire_screen_studio_event(int event, int flag);

void screen_engine_render(void);
void vdestroy_screen_engine(MkHdr* hdr);

void screen_engine_fire_switches(int port, unsigned int switches, int plyr_idx);

void set_target_game_mode(int menu_player_arg, int mode);

void* get_screen_pdata(void);
void screen_share_pdata(MkHdr* share);
extern void screen_engine_cleanup(void);
int get_menu_mode_sub_var(void);
void set_button_repeat_time(int ticks);
void set_default_button_repeat_time(void);
void set_popup_title_text(const char* text);
char* get_current_screen_name(void);
void set_popup_message_text(const char* text);
void set_popup_options_text(const char* text);
void refresh_screen_by_name(char* name);
int get_multi_profile_cursor_p2(void);
void set_popup_type(int type);
int get_gameoption_exitwithsave(void);
void set_gameoption_exitwithsave(int save);
void refresh_active_screen(void);
int get_multi_profile_cursor_p1(void);
void ppc_set_stage_value(int stage);
int ppc_get_stage_value(void);

extern int pause_player;
extern char* number_strings[];

#ifdef __cplusplus
}

int GetArtSlot(void);
struct RwTexture* GetScreenPolyTexture(void* poly);
void SetScreenPolyTexture(void* poly, struct RwTexture* tex);
#endif

#endif
