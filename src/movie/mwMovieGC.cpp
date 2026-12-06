#include "cri/adx_sugc.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "movie/mwMovie.h"
#include "movie/mwMovie_platform.h"

static int mwMovie_video_initialized;

extern "C" void __mwMovie_initVideo(void)
{
}

extern "C" void __mwMovie_startVideo(_mwMovPlayer* player)
{
    if (MoviePlayerSetup.start != 0) {
        MoviePlayerSetup.start(player->create.width, player->create.height);
    }
    mwMovie_video_initialized = 1;
}

extern "C" void __mwMovie_shutdownVideo(void)
{
    if (MoviePlayerSetup.stop != 0) {
        MoviePlayerSetup.stop();
    }
    mwMovie_video_initialized = 0;
}

extern "C" void __mwMovie_syncFrame(void)
{
    VIWaitForRetrace();
}

extern "C" void displayMovieFrame(_mwMovPlayer* player)
{
    if (player == 0) {
        OSPanic("mwMovieGC.cpp", 0x93, "Assertion failure: player != 0L");
    }
    if (MoviePlayerSetup.process != 0) {
        MoviePlayerSetup.process(player, player->frame.frame,
                                 player->frame.width, player->frame.height,
                                 player->create.output_width,
                                 player->create.output_height, 0);
    }
}

extern "C" void initADXwithPC(const char* path, int audio_enable)
{
    initADXwithDVD(path, audio_enable);
}

extern "C" void initADXwithMEM(int)
{
}

extern "C" void initADXwithDVD(const char*, int)
{
    ADXGC_SetupDvdFs(0);
}

extern "C" void shutdownADX(void)
{
}
