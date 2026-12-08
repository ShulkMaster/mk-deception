#ifndef MOVIE_MWMOVIE_PLATFORM_H
#define MOVIE_MWMOVIE_PLATFORM_H

#include "dolphin/types.h"
#include "movie/mwMovie.h"
#include "movie/mwsfx.h"

typedef struct MwsPlayer MwsPlayer;

struct _mwMovPlayer {
    MwsPlayer* player_handle;
    int reserved_04;
    MwsFrameInfo frame;
    int state;
    MwMovieCreateParams create;
    unsigned short fade_frame;
    unsigned short reserved_AE;
    int previous_frame;
    int reserved_B4;
};

typedef int (*MovieTapoutCallback)(void);
typedef void (*MovieStartCallback)(unsigned short, unsigned short);
typedef void (*MovieStopCallback)(void);
typedef void (*MovieVsyncCallback)(void);
typedef void (*MovieProcessCallback)(_mwMovPlayer*, void*, int, int,
                                     unsigned short, unsigned short, int);
typedef void (*MovieDiscErrorCallback)(void);

typedef struct mwMovieSetup {
    int once;
    int initialized;
    float refresh_rate;
    float volume;
    const char* path;
    MovieTapoutCallback tapout;
    MovieStartCallback start;
    MovieStopCallback stop;
    MovieVsyncCallback vsync;
    MovieProcessCallback process;
    MovieDiscErrorCallback disc_error;
    int cri_error;
} mwMovieSetup;

RETAIL_LAYOUT_CHECK(MwMoviePlayerSizeCheck, sizeof(_mwMovPlayer) == 0xB8);
RETAIL_LAYOUT_CHECK(MwMovieSetupSizeCheck, sizeof(mwMovieSetup) == 0x30);

extern mwMovieSetup MoviePlayerSetup;

#ifdef __cplusplus
extern "C" {
#endif

void __mwMovie_initVideo(void);
void __mwMovie_shutdownVideo(void);
void __mwMovie_syncFrame(void);
void initADXwithDVD(const char* path, int audio_enable);
void initADXwithPC(const char* path, int audio_enable);
void initADXwithMEM(int audio_enable);
void shutdownADX(void);

void __mwMovie_startVideo(_mwMovPlayer* player);
void displayMovieFrame(_mwMovPlayer* player);

#ifdef __cplusplus
}
#endif

#endif
