#include "game/settings.h"

#include "game/memcard.h"
#include "platform/gcmcardmsg.h"
#include "runtime/mk_pdata.h"
#include "runtime/cstring.h"
#include "runtime/utils.h"
#include "game/nbc.h"
#include "game/menu.h"
#include "platform/gcmcard.h"
#include "mw/mwScreenEngineGlue.h"

#ifdef VERSION_GQNE5D
#define SAVE_SETTINGS_PROC_PRIORITY 0x1F
#endif

#ifdef VERSION_SLUS_208_81
#define SAVE_SETTINGS_PROC_PRIORITY 0x1E
void func_00176C30(int device);
void func_00276100(void);
void func_00276D80(int device);
void func_00278A90(int device);
extern int D_005D6E2C;
extern int D_005D6E58;
extern int D_005D6E74;
#endif

GameSettings default_game_settings = {
    0.75f, 0.75f, 0.75f, 0.75f, 0.75f, 1.0f, 2, 2, 2, 2, 2, 60, 5, 3, 1,
    0,    0,    0,    0,    0,    0,   50, 50, 50, 50, 50, 85,
};

GameSettings game_settings;

int game_settings_status;
int game_settings_device;

static float p_save_game_settings(void);
static int find_first_potential_device_for_game_settings(void);
static int find_first_device_for_game_settings(void);

int get_kombat_difficulty(void) {
    return game_settings.kombat_difficulty;
}

void reset_default_gameplay_settings(void) {
    game_settings.kombat_difficulty = 2;
    game_settings.arcade_difficulty = 2;
    game_settings.puzzle_difficulty = 2;
    game_settings.rounds_to_win = 2;
    game_settings.puzzle_rounds_to_win = 2;
    game_settings.round_time = 60;
    game_settings.damage_level = 5;
    game_settings.blood_level = 3;
    game_settings.death_traps = 1;
}

void reset_default_audio_settings(void) {
    int channel;

    for (channel = 0; channel < 6; channel++) {
        game_settings.volume[channel] = default_game_settings.volume[channel];
    }
}

void set_game_option(int option_id, int value) {
    int index;

    index = option_id - 0x332C;
    switch (index) {
    case 0:
        if (value >= 0 && value < 5) {
            game_settings.kombat_difficulty = value;
        }
        break;
    case 1:
        if (value >= 0 && value < 5) {
            game_settings.arcade_difficulty = value;
        }
        break;
    case 2:
        if (value >= 0 && value < 5) {
            game_settings.puzzle_difficulty = value;
        }
        break;
    case 3:
        if (value >= 1 && value <= 3) {
            game_settings.rounds_to_win = value;
        }
        break;
    case 4:
        if (value >= 1 && value <= 2) {
            game_settings.puzzle_rounds_to_win = value;
        }
        break;
    case 5:
        if (value >= 20 && value <= 95) {
            if (value < game_settings.round_time) {
                game_settings.round_time -= 5;
                if (game_settings.round_time < 20) {
                    game_settings.round_time = 20;
                }
            } else {
                game_settings.round_time += 5;
                if (game_settings.round_time > 95) {
                    game_settings.round_time = 95;
                }
            }
        }
        break;
    case 6:
        if (value >= 0 && value <= 1) {
            game_settings.death_traps = value;
        }
        break;
    case 7:
        if (value >= 0 && value <= 3) {
            game_settings.blood_level = value;
        }
        break;
    }
}

int get_game_option(int option_id) {
    int index;

    index = option_id - 0x332C;
    switch (index) {
    case 0:
        return game_settings.kombat_difficulty;
    case 1:
        return game_settings.arcade_difficulty;
    case 2:
        return game_settings.puzzle_difficulty;
    case 3:
        return game_settings.rounds_to_win;
    case 4:
        return game_settings.puzzle_rounds_to_win;
    case 5:
        return game_settings.round_time;
    case 6:
        return game_settings.death_traps;
    case 7:
        return game_settings.blood_level;
    default:
        return 0;
    }
}

void set_volume(int channel, int percent) {
    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    game_settings.volume[channel] =
        0.005f + (float)percent / 100.0f;
}

int get_volume(int channel) {
    return game_settings.volume[channel] * 100.0f;
}

#pragma dont_inline on
int save_game_settings(void) {
#ifdef VERSION_GQNE5D
    const char* text;
    int result;

    for (;;) {
        text = nbc_find_text(0x3F, 1);
        result = save_settings_to_memcard_w_error(0, 2, text, &storage_status[0].settings, 0,
                                                  &storage_status[0].freeBlocks, &storage_status[0].freeBytes);
        if (result != 0) {
            game_settings_device = 0;
            return 1;
        }
        game_settings_device = -1;
        if (result == 0) {
            text = nbc_find_text(0x3F, 1);
            result = save_settings_to_memcard_w_error(1, 2, text, &storage_status[1].settings, 0,
                                                      &storage_status[1].freeBlocks, &storage_status[1].freeBytes);
            if (result != 0) {
                game_settings_device = 1;
                return 1;
            }
            game_settings_device = -1;
        }

        if (storage_status[0].status != STORAGE_STATUS_ABSENT ||
            storage_status[1].status != STORAGE_STATUS_ABSENT) {
            break;
        }
        mcard_msg_no_cards_at_settings();
        mcard_msg_end();
        if (mcard_msg_no_cards_at_settings_answer != 2) {
            break;
        }
    }

    if (get_language() == 2) {
        text = nbc_find_text(0x40, 1);
        mcard_msg_no_storage(text);
    } else {
        text = nbc_find_text(0x3F, 1);
        mcard_msg_no_storage(text);
    }
    mcard_msg_end();
    game_settings_device = -1;
    return 0;
#endif
#ifdef VERSION_SLUS_208_81
    StorageDevice* storage;
    const char* text;
    int device;
    int found;

    device = game_settings_device;
    found = 0;
    if (is_memcard_scanner_running() == 0) {
        update_storage_status(0);
    }
    if (device >= 0 && device < STORAGE_MAX_DEVICES) {
        storage = &storage_status[device];
        if (storage->status == STORAGE_STATUS_OK) {
            text = nbc_find_text(0x3E, 1);
            if (save_settings_to_memcard_w_error(device, 1, text, &storage->settings, 0, &storage->freeBlocks,
                                                 &storage->freeBytes) != 0) {
                game_settings_device = device;
                return 1;
            }
            game_settings_device = -1;
        }
    }

    for (;;) {
        if (is_memcard_scanner_running() == 0) {
            update_storage_status(0);
        }
        if (found == 0) {
            device = find_first_device_for_game_settings();
            if (device != -1) {
                found = 1;
            }
        }
        if (found == 0) {
            device = find_first_potential_device_for_game_settings();
            if (device != -1) {
                func_00276D80(device);
                if (D_005D6E58 == 1) {
                    func_00176C30(device);
                    found = 1;
                } else {
                    found = 0;
                }
                mcard_msg_end();
            }
        }
        if (found != 0) {
            storage = &storage_status[device];
            text = nbc_find_text(0x3E, 1);
            if (save_settings_to_memcard_w_error(device, 1, text, &storage->settings, 0, &storage->freeBlocks,
                                                 &storage->freeBytes) != 0) {
                game_settings_device = device;
                return 1;
            }
            game_settings_device = -1;
            return 0;
        }
        if (storage_status[0].status == STORAGE_STATUS_ABSENT && storage_status[1].status == STORAGE_STATUS_ABSENT) {
            func_00276100();
            mcard_msg_end();
            if (D_005D6E74 == 2) {
                continue;
            }
        }
        if (storage_status[0].status == STORAGE_STATUS_FULL) {
            func_00278A90(0);
            mcard_msg_end();
            if (D_005D6E2C == 2) {
                continue;
            }
        }
        if (storage_status[1].status == STORAGE_STATUS_FULL) {
            func_00278A90(1);
            mcard_msg_end();
            if (D_005D6E2C == 2) {
                continue;
            }
        }
        break;
    }

    if (get_language() == 2) {
        text = nbc_find_text(0x3F, 1);
        mcard_msg_no_storage(text);
    } else {
        text = nbc_find_text(0x3E, 1);
        mcard_msg_no_storage(text);
    }
    mcard_msg_end();
    game_settings_device = -1;
    return 0;
#endif
}
#pragma dont_inline reset

void save_game_settings_in_action_handler(void) {
    MkProc* proc;

    proc = find_mkproc_pid(0x300D);
    if (proc != 0) {
        return;
    }
    _create_mkproc_generic_bigstack(0x300D, SAVE_SETTINGS_PROC_PRIORITY, p_save_game_settings, 0, 0);
}

static float p_save_game_settings(void) {
    save_game_settings();
    _mkproc_sleep_ticks = 1.0f;
    aproc->vtbl->sleep();
    fire_screen_studio_event(0x1FEB, 0);
    return -1.0f;
}

static int find_first_potential_device_for_game_settings(void) {
    int count = 0;
    int device = 0;
    int found = 0;

    while (found == 0 && count < STORAGE_MAX_DEVICES) {
        if (storage_status[device].status == STORAGE_STATUS_NO_FILE ||
            storage_status[device].status == STORAGE_STATUS_UNFORMATTED) {
            found = 1;
        } else {
            device++;
            count++;
            if (device >= STORAGE_MAX_DEVICES) {
                device = 0;
            }
        }
    }
    if (found != 0) {
        return device;
    }
    return -1;
}

static int find_first_device_for_game_settings(void) {
    int count = 0;
    int device = 0;
    int found = 0;

    while (found == 0 && count < STORAGE_MAX_DEVICES) {
        if (storage_status[device].status == STORAGE_STATUS_OK) {
            found = 1;
        } else {
            device++;
            count++;
            if (device >= STORAGE_MAX_DEVICES) {
                device = 0;
            }
        }
    }
    if (found != 0) {
        return device;
    }
    return -1;
}

static int load_gsettings(int device) {
    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return 0;
    }
    if (is_device_present(device) != 0) {
        memcpy(&game_settings, &storage_status[device].settings, sizeof(GameSettings));
        game_settings_status = 1;
        game_settings_device = device;
        push_video_settings();
        return 1;
    }
    return 0;
}

int load_game_settings(void) {
    int selected;
    int result = 0;

    if (is_memcard_scanner_running() == 0) {
        update_storage_status(0);
    }
    selected = find_first_device_for_game_settings();
    if (selected != -1) {
        result = load_gsettings(selected);
    }
    return result;
}

void memory_move_game_setting(GameSettings* dst, const GameSettings* src) {
    memcpy(dst, src, sizeof(GameSettings));
}

void set_gsettings_to_default(GameSettings* dst) {
    memcpy(dst, &default_game_settings, sizeof(GameSettings));
}

int save_gsettings(int device) {
    StorageDevice* storage;

    if (device < 0 || device >= STORAGE_MAX_DEVICES) {
        return 0;
    }
    storage = &storage_status[device];
    if (storage->status == STORAGE_STATUS_OK) {
        memcpy(&storage->settings, &game_settings, sizeof(GameSettings));
        return 1;
    }
    return 0;
}

void init_gsettings(void) {
    memcpy(&game_settings, &default_game_settings, sizeof(GameSettings));
    game_settings_status = 0;
    game_settings_device = -1;
}
