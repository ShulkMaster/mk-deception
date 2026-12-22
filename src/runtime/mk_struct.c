#include "runtime/mk_struct.h"
#include "platform/display.h"

#include "mw/mwMem.h"
#include "mw/mwMemHeap.h"
#include "game/plyr.h"
#include "game/game_info.h"
#include "game/game.h"
#include "game/settings.h"
#include "game/attract.h"
#include "game/cloth.h"
#include "game/controller.h"
#include "runtime/fonts.h"
#include "runtime/image.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/utils.h"
#include "runtime/mk_mem.h"
#include "runtime/anim_api.h"
#include "runtime/mk_obj.h"
#include "game/weapon.h"

MkPtr* mkptr_list = 0;
MkPtr* free_mkptrs = 0;
MkPtr* master_clean_up_list = 0;
static int net_override_instance = 0;
static int net_instance_value = 0;
int global_instance_ctr = 0;

static void pull_mkptr(MkPtr* ptr);
void insert_mkptr_on_freelist(MkPtr* ptr);
void append_mkptr(MkPtr* insert, MkPtr** list);

static void discard_mkptr(MkPtr* ptr) {
    ptr->hdr = 0;
    destroy_mkptr(ptr);
}

MkHdr* get_mkhdr(MkHdrVtable* vtbl, unsigned int size) {
    MkHdr* hdr;

    if (size <= 0x40U) {
        hdr = _mwMemMalloc(fixed_block_16_heap, size, 4, "get_mkhdr", 0, 0);
    } else if (size <= 0x80U) {
        hdr = _mwMemMalloc(fixed_block_32_heap, size, 4, "get_mkhdr", 0, 0);
    } else if (size <= 0x100U) {
        hdr = _mwMemMalloc(fixed_block_64_heap, size, 4, "get_mkhdr", 0, 0);
    } else if (size <= 0x200U) {
        hdr = _mwMemMalloc(fixed_block_128_heap, size, 4, "get_mkhdr", 0, 0);
    } else if (size <= 0x800U) {
        hdr = _mwMemMalloc(fixed_block_512_heap, size, 4, "get_mkhdr", 0, 0);
    } else if (size <= 0x1000U) {
        hdr = _mwMemMalloc(fixed_block_1024_heap, size, 4, "get_mkhdr", 0, 0);
    } else {
        hdr = _mwMemMalloc(wave_heap, size, 4, "get_mkhdr", 0, 0);
    }
    if (hdr == 0) {
        return 0;
    }
    hdr->vtbl = vtbl;
    mk_set_instance(&hdr->instance);
    return hdr;
}

void mkhdr_memfree(MkHdr* hdr) {
    _mwMemFree(hdr, 0, 0);
}

MkHdr* as_mkhdr(MkHdr* hdr) {
    return hdr;
}

void destroy_list(MkPtr** list) {
    destroy_mkptrs(*list);
    *list = 0;
}

void mk_set_instance(unsigned int* instance_out) {
    if (net_override_instance != 0) {
        unsigned int value = net_instance_value;
        net_override_instance = 0;
        *instance_out = value;
        return;
    }
    global_instance_ctr--;
    *instance_out = global_instance_ctr;
}

MkHdr* first_mkhdr(MkPtr** list) {
    MkPtr* cur;
    MkHdr* hdr;

    while (1) {
        cur = *list;
        if (cur == 0) {
            break;
        }
        hdr = cur->hdr;
        if (hdr != 0) {
            if (cur->instance == hdr->instance) {
                return hdr;
            }
        }
        discard_mkptr(cur);
    }
    return 0;
}

MkPtr* first_mkptr(MkPtr** list) {
    MkPtr* cur;
    MkHdr* hdr;

    while (1) {
        cur = *list;
        if (cur == 0) {
            break;
        }
        hdr = cur->hdr;
        if (hdr != 0) {
            if (cur->instance == hdr->instance) {
                return cur;
            }
        }
        discard_mkptr(cur);
    }
    return 0;
}

MkPtr* next_mkptr(MkPtr* ptr) {
    MkPtr* cur;
    MkHdr* hdr;

    while (1) {
        cur = ptr->next;
        if (cur == 0) {
            break;
        }
        hdr = cur->hdr;
        if (hdr != 0) {
            if (cur->instance == hdr->instance) {
                return cur;
            }
        }
        ptr = cur->next;
        discard_mkptr(cur);
        if (ptr == 0) {
            break;
        }
    }
    return 0;
}

void purge_master_clean_up_list(void) {
    MkPtr* ptr;

    ptr = first_mkptr(&master_clean_up_list);
    while (ptr != 0) {
        ptr = next_mkptr(ptr);
    }
}

void mk_system_init(void) {
    force_bgnd_num = -1;
    set_mode_of_play(0xD);
    g_game_info.elapsed_seconds = 0;
    g_game_info.play_seconds = 0;
    init_port_info_struct();
    game_settings.field_4C = 0;
    game_settings.field_50 = 0;
    init_cmdscript_system();
    g_game_info.feature_flags_word = 0;
    atm_reset_current_page(0);
    reset_game_state();
    push_game_state(0);
    mk_system_reset();
    init_player_switch_maps();
    init_plyr_info_struct(&g_game_info.plyr0);
    init_plyr_info_struct(&g_game_info.plyr1);
    init_bet_info_struct();
}

void mk_system_reset(void) {
    mwMemHeapWipe(wave_heap);
    setup_fixed_block_heaps();
    init_global_vars();
    reset_ani_data_space();
    reset_wave_mem();
    init_mkproc();
    init_weapon_trails();
    start_obj_proc();
    init_2d_obj_lists();
    start_bone_hierarchy_proc();
    start_cloth_proc();
    start_morph_proc();
    set_background_color(0, 0, 0, 0xFF);
    init_font_system();
}

void init_free_mkptrs(void) {
    int count;
    int i;

    count = get_mkptr_count();
    for (i = 0; i < count; i++) {
        mkptr_list[i].hdr = 0;
        mkptr_list[i].next = 0;
        mkptr_list[i].prev = 0;
        mkptr_list[i].list = 0;
        mkptr_list[i].instance = 0;
    }
    free_mkptrs = 0;
    for (i = 0; i < count; i++) {
        insert_mkptr_on_freelist(&mkptr_list[i]);
    }
}

static MkPtr* _get_mkptr(void) {
    MkPtr* ptr;

    ptr = free_mkptrs;
    if (ptr != 0) {
        free_mkptrs = ptr->next;
        ptr->flags_word = 0;
        ptr->hdr = 0;
        ptr->next = 0;
        ptr->prev = 0;
        ptr->list = 0;
        ptr->instance = 0;
    }
    return ptr;
}

MkPtr* get_mkptr_owns_mkhdr(MkHdr* hdr) {
    MkPtr* ptr;

    ptr = _get_mkptr();
    if (ptr != 0) {
        ptr->instance = hdr->instance;
        ptr->hdr = hdr;
    }
    return ptr;
}

MkPtr* get_mkptr_not_owns_mkhdr(MkHdr* hdr) {
    MkPtr* ptr;

    ptr = _get_mkptr();
    if (ptr != 0) {
        ptr->instance = hdr->instance;
        ptr->hdr = hdr;
        ptr->no_own = 1;
    }
    return ptr;
}

MkPtr* mk_insert(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = get_mkptr_owns_mkhdr(hdr);
    if (ptr != 0) {
        insert_mkptr(ptr, list);
    }
    return ptr;
}

MkPtr* mk_insert_no_own(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = get_mkptr_not_owns_mkhdr(hdr);
    if (ptr != 0) {
        insert_mkptr(ptr, list);
    }
    return ptr;
}

MkPtr* mk_append(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = get_mkptr_owns_mkhdr(hdr);
    if (ptr != 0) {
        append_mkptr(ptr, list);
    }
    return ptr;
}

MkPtr* mk_append_after_mkptr(MkHdr* hdr, MkPtr* after) {
    MkPtr* ptr;

    ptr = get_mkptr_owns_mkhdr(hdr);
    if (ptr != 0) {
        append_mkptr_after(ptr, after);
    }
    return ptr;
}

MkPtr* mk_pull(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = find_in_mklist(hdr, list);
    if (ptr != 0) {
        pull_mkptr(ptr);
    }
    return ptr;
}

void mk_pull_discard(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = mk_pull(hdr, list);
    if (ptr != 0) {
        discard_mkptr(ptr);
    }
}

void mk_pull_destroy(MkHdr* hdr, MkPtr** list) {
    MkPtr* ptr;

    ptr = mk_pull(hdr, list);
    if (ptr != 0) {
        destroy_mkptr(ptr);
    }
}

static void pull_mkptr(MkPtr* ptr) {
    MkPtr** list;
    MkPtr* prev;
    MkPtr* next;

    list = ptr->list;
    if (list != 0) {
        prev = ptr->prev;
        next = ptr->next;
        if (prev != 0) {
            prev->next = next;
        } else {
            *list = next;
        }
        if (next != 0) {
            next->prev = prev;
        }
        ptr->prev = 0;
        ptr->next = 0;
        ptr->list = 0;
    }
}

void destroy_mkptr(MkPtr* ptr) {
    MkHdr* hdr;

    if (ptr->list != 0) {
        pull_mkptr(ptr);
    }
    hdr = ptr->hdr;
    if (hdr != 0) {
        if (ptr->no_own == 0) {
            if (ptr->instance == hdr->instance) {
                if (hdr->instance != 0) {
                    hdr->vtbl->destroy(hdr);
                }
            }
        }
    }
    ptr->instance = 0;
    ptr->hdr = 0;
    insert_mkptr_on_freelist(ptr);
}

void destroy_mkptrs(MkPtr* head) {
    MkPtr* next;

    while (head != 0) {
        next = head->next;
        destroy_mkptr(head);
        head = next;
    }
}

void discard_mkptrs(MkPtr* head) {
    MkPtr* next;

    while (head != 0) {
        next = head->next;
        discard_mkptr(head);
        head = next;
    }
}

void discard_list(MkPtr** list) {
    discard_mkptrs(*list);
    *list = 0;
}

void insert_mkptr_on_freelist(MkPtr* ptr) {
    ptr->list = &free_mkptrs;
    ptr->next = free_mkptrs;
    ptr->prev = 0;
    if (free_mkptrs != 0) {
        free_mkptrs->prev = ptr;
    }
    free_mkptrs = ptr;
}

void insert_mkptr(MkPtr* insert, MkPtr** list) {
    insert->list = list;
    insert->next = *list;
    insert->prev = 0;
    if (*list != 0) {
        (*list)->prev = insert;
    }
    *list = insert;
}

void append_mkptr(MkPtr* insert, MkPtr** list) {
    MkPtr* cur;

    cur = *list;
    if (cur == 0) {
        insert_mkptr(insert, list);
    } else {
        while (cur != 0) {
            if (cur->next == 0) {
                append_mkptr_after(insert, cur);
                break;
            }
            cur = cur->next;
        }
    }
}

void append_mkptr_after(MkPtr* insert, MkPtr* after) {
    MkPtr* next;

    insert->list = after->list;
    next = after->next;
    after->next = insert;
    insert->next = next;
    if (next != 0) {
        next->prev = insert;
    }
    insert->prev = after;
}

void insert_mkptr_before(MkPtr* insert, MkPtr* before) {
    MkPtr* prev;

    insert->list = before->list;
    insert->next = before;
    prev = before->prev;
    before->prev = insert;
    insert->prev = prev;
    if (prev != 0) {
        prev->next = insert;
        return;
    }
    if (insert->list != 0) {
        *insert->list = insert;
    }
}

MkPtr* find_in_mklist(MkHdr* hdr, MkPtr** list) {
    MkHdr* cur_hdr;
    MkPtr* cur;
    MkPtr* next;

    cur = *list;
    while (cur != 0) {
        cur_hdr = cur->hdr;
        if (cur->instance != cur_hdr->instance) {
            next = cur->next;
            discard_mkptr(cur);
            cur = next;
        } else if (hdr == cur_hdr) {
            return cur;
        } else {
            cur = cur->next;
        }
    }
    return 0;
}

void apply_to_mklist(MkListApplyFn fn, MkPtr** list) {
    MkPtr* next;
    MkPtr* cur;
    MkHdr* hdr;

    if (list == 0) {
        return;
    }
    cur = *list;
    while (cur != 0) {
        hdr = cur->hdr;
        if (cur->instance != hdr->instance) {
            next = cur->next;
            discard_mkptr(cur);
            cur = next;
        } else {
            fn(hdr);
            cur = cur->next;
        }
    }
}

void vdestroy_mkhdr_generic(MkHdr* hdr) {
    hdr->instance = 0;
    _mwMemFree(hdr, 0, 0);
}

MkHdr* get_mkhdr_generic(unsigned int size) {
    return get_mkhdr(&vtbl_mkhdr_generic, size);
}
