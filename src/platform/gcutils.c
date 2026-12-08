#include "platform/gcutils.h"

#include "dolphin/gx.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "platform/display.h"
#include "rw/gamecube.h"
#include "platform/os_types.h"
#include "runtime/cstring.h"
#include "platform/gcdisplay.h"
#include "platform/gcio.h"
#include "dolphin/vm.h"
#include "game/konquest_save.h"
#include "game/mcardmsg.h"
#include "runtime/utils.h"

struct GcFilter {
    unsigned char values[7];
};

RWbamemoryUnk02 mem_funcs;
static OSAlarm reset_watch_alarm;
static OSThread reset_thread;
static OSMutex gp_mutex;
static unsigned char reset_handler_stack[0x820];

int feedback_blendrate = 0xE0;
int gc_screen_brightness = 10;

static int reset_watch_is_running;
static OSThread* game_main_thread;
int gap_08_8051032C_sbss;
static unsigned int ticks_per_msec;
static unsigned int ticks_per_usec;
static int display_offset_save_x;
static int display_offset_save_y;
int display_offset_x;
int display_offset_y;
int old_use_feedback_effect;

static void reset_watch(OSAlarm* alarm, OSContext* context);

int use_feedback_effect = 0;
static int reset_watch_is_running = 0;
static OSThread* game_main_thread = 0;
static int gc_must_reset = 0;

void init_debug_timers(void) {
    ticks_per_msec = OSMillisecondsToTicks(1);
    ticks_per_usec = OSMicrosecondsToTicks(1);
}

long long debug_get_msec_timer(void) {
    return OSTicksToMilliseconds(OSGetTime());
}

long long debug_get_usec_timer(void) {
    return (OSGetTime() * 8) / (OS_TIMER_CLOCK / 125000);
}

char* pathname_create(const char* path, int prepend_art_path) {
    const char* art_path = "/art/";
    int i;

    if (path != 0) {
        if (prepend_art_path != 0) {
            strcpy(pathname_buffer, art_path);
        }
        if (prepend_art_path != 0) {
            strcat(pathname_buffer, path);
        } else {
            strcpy(pathname_buffer, path);
        }
        for (i = 0; pathname_buffer[i] != '\0'; i++) {
            if (pathname_buffer[i] == '\\') {
                pathname_buffer[i] = '/';
            }
        }
        return pathname_buffer;
    }
    return 0;
}

int is_pal_mode(void) {
    int format = VIGetTvFormat();
    int pal_mode;

    switch (format) {
    case 1:
    case 5:
        pal_mode = 1;
        break;
    default:
        pal_mode = 0;
        break;
    }
    return pal_mode;
}

int refresh_rate(void) {
    int format = VIGetTvFormat();
    int rate;

    switch (format) {
    case 1:
        rate = 50;
        break;
    default:
        rate = 60;
        break;
    }
    return rate;
}

void adjust_display_offset(int x, int y, int reset) {
    int x_origin;
    int format;
    int pal_mode;

    if (reset == 0) {
        display_offset_x += x;
        display_offset_y += y;
        if (display_offset_x > 12) display_offset_x = 12;
        if (display_offset_x < -12) display_offset_x = -12;
        if (display_offset_y > 12) display_offset_y = 12;
        if (display_offset_y < -12) display_offset_y = -12;
    } else {
        display_offset_x = 0;
        display_offset_y = 0;
    }
    if (_RwDlRenderMode != 0) {
        format = VIGetTvFormat();
        switch (format) {
        case 1:
        case 5:
            pal_mode = 1;
            break;
        default:
            pal_mode = 0;
            break;
        }
        x_origin = 40;
        if (pal_mode != 0) {
            x_origin = 30;
        }
        _RwDlRenderMode->viXOrigin = x_origin + display_offset_x;
    } else {
        return;
    }
    if (_RwDlRenderMode != 0) {
        _RwDlRenderMode->viYOrigin = display_offset_y;
    } else {
        return;
    }
    VIConfigure(_RwDlRenderMode);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
}

/* TODO: [provisional] linker-stripped (MAP UNUSED 0x48); body from the inlined copies in do_gamecube_reset and handle_reset_switch, compiles to 0x44. */
static void kill_thread_safely(OSThread** thread) {
    if (thread != 0 && *thread != 0) {
        OSCancelThread(*thread);
        *thread = 0;
    }
}

void* do_gamecube_reset(void* argument) {
    int progressive;

    OSLockMutex(&gp_mutex);
    kill_thread_safely(&game_main_thread);
    GXDrawDone();
    GXAbortFrame();
    GXDrawDone();
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    VMQuit();
    if (reset_watch_is_running != 0) {
        OSCancelAlarm(&reset_watch_alarm);
    }
    turn_rumble_off(0);
    turn_rumble_off(1);
    turn_rumble_off(2);
    turn_rumble_off(3);
    progressive = is_progressive_scan_mode();
    OSResetSystem(0, progressive, 0);
}

void gc_movie_start(void) {
    int pal_mode;
    int format;

    display_offset_save_x = display_offset_x;
    display_offset_save_y = display_offset_y;
    format = VIGetTvFormat();
    switch (format) {
    case 1:
    case 5:
        pal_mode = 1;
        break;
    default:
        pal_mode = 0;
        break;
    }
    if (pal_mode != 0) {
        adjust_display_offset(30, 0, 1);
    } else {
        adjust_display_offset(0, 0, 1);
    }
}

const char* get_movie_path(void) {
    return "/moviegc/";
}

void handle_reset_switch(void) {
    if (gc_must_reset != 0) {
        OSLockMutex(&gp_mutex);
        kill_thread_safely(&game_main_thread);
        GXDrawDone();
        GXAbortFrame();
        GXDrawDone();
        VISetBlack(1);
        VIFlush();
        VIWaitForRetrace();
        VMQuit();
        if (reset_watch_is_running != 0) {
            OSCancelAlarm(&reset_watch_alarm);
        }
        turn_rumble_off(0);
        turn_rumble_off(1);
        turn_rumble_off(2);
        turn_rumble_off(3);
        OSResetSystem(0, is_progressive_scan_mode(), 0);
    }
}

static void reset_watch(OSAlarm* alarm, OSContext* context) {
    static int f_reset_button_pressed = 0;
    static int must_reset = 0;
    int reset_pressed;

    reset_pressed = OSGetResetButtonState();
    if (reset_pressed != 0) {
        f_reset_button_pressed = 1;
    }
    if (f_reset_button_pressed != 0 && reset_pressed == 0) {
        must_reset = 1;
    }
    if (must_reset != 0 && f_writing_to_memcard == 0 &&
        f_writing_konquest_profile == 0) {
        OSResumeThread(&reset_thread);
        OSYieldThread();
    }
}

void gc_grab_renderpipe(void) {
    OSLockMutex(&gp_mutex);
}

void gc_release_renderpipe(void) {
    OSUnlockMutex(&gp_mutex);
}

void gc_start_reset_watch(void) {
    if (reset_watch_is_running == 0) {
        OSInitMutex(&gp_mutex);
        game_main_thread = OSGetCurrentThread();
        OSCreateThread(&reset_thread, do_gamecube_reset, 0,
                       &reset_handler_stack[0x800], 0x800, 0, 1);
        OSCreateAlarm(&reset_watch_alarm);
        OSSetPeriodicAlarm(&reset_watch_alarm, 0, OSMillisecondsToTicks(16),
                           reset_watch);
        reset_watch_is_running = 1;
    }
}

void gc_stop_reset_watch(void) {
    if (reset_watch_is_running != 0) {
        OSCancelAlarm(&reset_watch_alarm);
        OSCancelThread(&reset_thread);
        reset_watch_is_running = 0;
    }
}

int get_platform_language_setting(void) {
    switch (OSGetLanguage()) {
    case 3:
        return 1;
    case 1:
        return 2;
    case 2:
        return 3;
    case 4:
        return 4;
    case 0:
    default:
        return 0;
    }
}

void render_startup(void) {}

int is_widescreen_mode(void) {
    return 0;
}

void render_post_3D_effect(void) {
    static int bPostEffectBuffersInitialized = 0;

    if (bPostEffectBuffersInitialized == 0) {
        setup_post_effect_buffers();
        bPostEffectBuffersInitialized = 1;
    }
    if (use_feedback_effect != 0) {
        feedback_effect();
    }
    old_use_feedback_effect = use_feedback_effect;
}

void set_gc_display_props(int brightness) {
    gc_screen_brightness = (brightness - 50) / 6 + 10;
}

void adjust_gamma(void) {
    struct GcFilter filter = {0};

    filter.values[0] = gc_screen_brightness - 2;
    filter.values[1] = gc_screen_brightness - 2;
    filter.values[2] = gc_screen_brightness;
    filter.values[3] = gc_screen_brightness + 2;
    filter.values[4] = gc_screen_brightness;
    filter.values[5] = gc_screen_brightness - 2;
    filter.values[6] = gc_screen_brightness - 2;
    pokeFilter(&filter);
}

void gc_setup_render_mode(unsigned int pixel_format) {
    static int count = 0;

    count = ~count;
    GXSetPixelFmt(_RwDlPixelFormat = pixel_format != 0, 0);
    adjust_gamma();
}

void gc_enable_alpha_writes(unsigned int enable) {
    GXSetAlphaUpdate(enable);
}

void clear_alpha_channel(void) {}

void set_texture_mipmap_KL_manual(RwTexture* texture, int k, float l) {
}
