#ifndef RUNTIME_SECTION_H
#define RUNTIME_SECTION_H

#include "runtime/section_types.h"

typedef struct PlyrPdata PlyrPdata;
typedef struct MkProc MkProc;

extern MkProc* saved_aproc;
extern SectionSlotDef* section_memory_maps[12];

#define SECTION_MEMORY_SCHEME_ATTRACT 9
#define SEC_SLOT_HANDLE_ATTRACT_LEGAL 0x90046

int load_systemart_phase_2(void);
int load_systemart_phase_1(void);
void load_art_section_by_name(int handle, const char* name);
void load_art_section_by_name_async(int handle, const char* name);
int get_shared_art_section_for_plyr_pdata(PlyrPdata* pdata);
int get_shared_art_section_for_player(MkObj* player);
void add_art_section(int handle, MkFileInfo* info);
#ifdef VERSION_GQNE5D
void load_art_section_language(int handle, MkFileInfo* info);
#endif
void load_art_section(int handle, MkFileInfo* info);
#ifdef VERSION_SLUS_208_81
static inline void load_art_section_language(int handle, MkFileInfo* info) {
    load_art_section(handle, info);
}
#endif
void load_art_section_async_language(int handle, MkFileInfo* info);
void add_anim_section_by_name_async_pal(int handle, const char* name,
                                        AniData** palette_table,
                                        int allow_duplicate, int clear_palette);
void add_anim_section_async_pal(int handle, MkFileInfo* info,
                                AniData** palette_table, int allow_duplicate,
                                int clear_palette);
void add_anim_section_by_name_async(int handle, const char* name,
                                    AniData** palette_table,
                                    int allow_duplicate, int clear_palette);
int add_anim_section_async(int handle, MkFileInfo* info,
                           AniData** palette_table, int allow_duplicate,
                           int clear_palette);
#ifdef __cplusplus
extern "C"
#endif
void wait_for_slot_load(int handle);
int load_art_section_async(int handle, MkFileInfo* info);
#ifdef __cplusplus
extern "C"
#endif
void add_art_section_by_name_async_language(int handle, const char* name);
void add_art_section_by_name_async(int handle, const char* name);
#ifdef __cplusplus
extern "C"
#endif
int add_art_section_async(int handle, MkFileInfo* info);
#ifdef __cplusplus
extern "C"
#endif
void unload_section_slot_file(int handle, int file_index);
#ifdef __cplusplus
extern "C"
#endif
void unload_section_slot(int handle);
int is_section_loading_or_loaded(int handle, MkFileInfo* info);
SecSlotFileEntry* get_nth_sec_slot_file_from_handle(int handle, int index);
#ifdef __cplusplus
extern "C"
#endif
int get_slot_file_count(int handle);
void init_section_system(void);
int get_current_section_memory_scheme(void);
void set_section_memory_scheme(int scheme);

#endif
