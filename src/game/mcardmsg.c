#include "game/mcardmsg.h"

#include "game/game_info.h"
#include "runtime/mk_proc.h"
#include "runtime/cstring.h"
#include "runtime/section.h"
#include "runtime/utils.h"
#include "platform/io.h"
#include "platform/gcmcardmsg.h"
#include "game/controller.h"
#include "game/menu.h"
#include "mw/mwScreenEngineGlue.h"

#define GAME_STATE_MCARD_HAULT 0x1A

#ifdef VERSION_GQNE5D
#define MCARD_MSG_ROUTINE_MAX 0x2E
#endif

#ifdef VERSION_SLUS_208_81
#define MCARD_MSG_ROUTINE_MAX 0x3A
#endif

#define POPUP_TYPE_DEFAULT 2
#define POPUP_TYPE_COUNT 0xD
#define POPUP_OPTIONS_TEXT_MAX 0x80
#define POPUP_BODY_TEXT_MAX 0x200
#define POPUP_TITLE_TEXT_MAX 0x100
#define MCARD_MSG_REMOVE_SCREEN_EVENT 0x1FAB

int memcard_online_save_port = -1;
unsigned char gap_07_8050FC3C_sdata[4] = {0, 0, 0, 0};

int gap_08_80510DFC_sbss;
int f_writing_to_memcard;
int mcard_hault_msg_active;
int mcard_msg_active;

int get_p2_pad(void) {
    if (memcard_online_save_port == -1) {
        return g_game_info.plyr1.pad_index;
    }
    return -1;
}

int get_p1_pad(void) {
    if (memcard_online_save_port == -1) {
        return g_game_info.plyr0.pad_index;
    }
    return memcard_online_save_port;
}

void set_memcard_popup_message_type(int type) {
    if (type < 0 || type >= POPUP_TYPE_COUNT) {
        type = POPUP_TYPE_DEFAULT;
    }
    set_popup_type(type);
}

void set_memcard_popup_message_options_text(const char* text) {
    if ((int)strlen(text) >= POPUP_OPTIONS_TEXT_MAX) {
        set_popup_options_text("uninitalized");
        return;
    }
    set_popup_options_text(text);
}

void set_memcard_popup_message_body_text(const char* text) {
    if (strlen(text) >= POPUP_BODY_TEXT_MAX) {
        set_popup_message_text("uninitalized");
        return;
    }
    set_popup_message_text(text);
}

void set_memcard_popup_message_title_text(const char* text) {
    if (strlen(text) >= POPUP_TITLE_TEXT_MAX) {
        set_popup_title_text("uninitalized");
        return;
    }
    set_popup_title_text(text);
}

void fire_up_memcard_mesage_screen(void) {
    int ssh;
    int scheme;

    ssh = get_pause_menu_ssh();
    scheme = get_current_section_memory_scheme();
    switch (scheme) {
    case 1:
        load_screen("konquest/popups/k_generic_popup", ssh, 0, 0);
        break;
    case 4:
    case 7:
    case 9:
    case 10:
        load_screen("common/c_generic_popup", ssh, 0, 0);
        break;
    default:
        vdebug_print_message("Current scheme is: %d\n", scheme);
    case 0:
    case 2:
    case 3:
    case 5:
    case 8:
        load_screen("pause_menu/pause_generic_popup", ssh, 0, 0);
        break;
    }
}

void mcmsg_nothing(void) {}

void mcard_msg_remove_screen(void) {
    fire_screen_studio_event(MCARD_MSG_REMOVE_SCREEN_EVENT, 0);
}

void init_memcard_msg_screen(void) {
    fire_screen_studio_event(MCARD_MSG_REMOVE_SCREEN_EVENT, 0);
    screen_engine_process_events();
    turn_all_rumble_motors_off();
}

void mcard_msg_handler(void) {
    unsigned int saved_disabled;
    int msg_id;

    msg_id = mcard_msg_active;
    if ((msg_id < 0) | (msg_id >= MCARD_MSG_ROUTINE_MAX + 1)) {
        mcard_hault_msg_active = 0;
        pause_procs(0);
        fire_screen_studio_event(MCARD_MSG_REMOVE_SCREEN_EVENT, 0);
    }
    saved_disabled = get_controller_disabled_state();
    turn_controllers_on();
    msg_routine_table[mcard_msg_active]();
    reapply_controller_disabled_state(saved_disabled);
}

int is_mcardmsg_active(void) {
    int active;

    active = 0;
    if (is_this_a_hault_message() != 0) {
        if (mcard_hault_msg_active == 1) {
            active = 1;
        }
    } else if (mcard_msg_active != 0) {
        active = 1;
    }
    return active;
}

int ck_mcard_msg(void) {
    return mcard_hault_msg_active;
}

void recover_from_message(void) {
    MkProc* proc;

    proc = aproc;
    f_writing_to_memcard = 0;
    if (proc != 0) {
        proc->flags.bits.skip_if_paused = 0;
    }
    pause_procs(0);
    if (is_this_a_hault_message() != 0) {
        if (get_game_state() == GAME_STATE_MCARD_HAULT) {
            pop_game_state(GAME_STATE_MCARD_HAULT);
        }
    }
    mcard_hault_msg_active = 0;
}

void prepare_for_haulting_message(void) {
    MkProc* proc;

    proc = aproc;
    mcard_hault_msg_active = 1;
    if (proc != 0) {
        proc->flags.bits.skip_if_paused = 0;
    }
    pause_procs(1);
    if (get_game_state() != GAME_STATE_MCARD_HAULT) {
        push_game_state(GAME_STATE_MCARD_HAULT);
    }
}

void prepare_for_sleeping_message(void) {
    MkProc* proc;

    proc = aproc;
    mcard_hault_msg_active = 0;
    proc->flags.bits.skip_if_paused = 1;
    pause_procs(1);
}
