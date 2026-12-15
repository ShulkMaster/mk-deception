#ifndef GAME_MEMCARD_H
#define GAME_MEMCARD_H

#include "runtime/asset.h"
typedef struct GameSettings GameSettings;

#include "game/storage_types.h"
#include "mwScreenEngine/TextureCollection.h"

#define DEVICE_AT(device) (&storage_status[(device)])

int init_memcard(void);
#ifdef __cplusplus
extern "C"
#endif
int get_mu_access_progress(void);
void set_mu_access_progress(int progress);
void reset_storage_device_status_structure(int device);
void storage_status_change_calculations(int device);
int create_new_mk5_profile_file(int device);
void region_data_corruption_message_handler(void);
int compare_checksums(const char* left, const char* right);

int load_from_memcard_w_error(int device, int mode, void* settings, char* cardName, int nameLen,
                              unsigned int* freeBlocks, int* freeBytes);
int save_to_memcard_w_error(int device, int mode, const char* title, void* settings, int flag,
                            unsigned int* freeBlocks, int* freeBytes);
int save_settings_to_memcard_w_error(int device, int mode, const char* title,
                                     GameSettings* settings, int flag,
                                     unsigned int* freeBlocks, int* freeBytes);
int save_konquest_region_to_memcard_w_error(
    int device, int slot, int mode, const char* title, unsigned char region,
    void* regionBuf, int flag, unsigned int* freeBlocks, int* freeBytes);
int load_konquest_region_from_memcard_w_error(
    int device, int slot, int mode, int region, void* buffer, char* cardName,
    int nameLen, unsigned int* freeBlocks, int* freeBytes);

void reset_format_or_recreate_flags(void);
void check_format_or_recreate(void);
void set_wls_left_cursor(int device);
int get_wls_left_cursor(void);

#ifdef __cplusplus
extern "C" {
#endif
void create_right_mc_icon_list(GVTexturePair out, int count);
void create_left_mc_icon_list(GVTexturePair out, int count);
void get_right_mcard_text_matrix(char** out);
void get_left_mcard_text_matrix(char** out);

void move_player_pin(unsigned char* src, unsigned char* dest);
void move_player_name(char* src, char* dest);
void get_storage_device_name_list(char** out);
void format_or_recreate_right_device(void);
void format_or_recreate_left_device(void);
int get_right_storage_device_display_status(void);
char* get_right_storage_device_name(void);
int get_left_storage_device_status(void);
char* get_left_storage_device_name(void);
void set_memcard_cursor_for(int delta);
void add_to_wls_left_cursor(int delta);

#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
extern "C"
#endif
char* get_right_storage_device_space_needed(void);
#ifdef __cplusplus
extern "C"
#endif
char* get_left_storage_device_space_needed(void);

int is_device_unformatted(int device);
int is_device_error(int device);
int is_device_full(int device);
int is_device_present(int device);
int is_storage_device_full(int device);

void insert_mu(int device, int arg1, int arg2);
void remove_mu(int device, int arg1, int arg2);

extern StorageDevice storage_status[STORAGE_MAX_DEVICES];
extern int g_bMemCardScreensDisabled;
extern int mu_access_progress;

int is_memcard_scanner_running(void);
void set_sal_cursor(int v);
void kill_async_memcard_scan(void);
void reset_sg_status(StorageDevice* device, int slot);
#endif
