#include "movie/MkMovies.h"

#include "movie/MovieConfig.h"
#include "movie/MovieManager.h"

#include "mw/mwMemHeap.h"
#include "mw/mwScreenEngineGlue.h"
#include "runtime/asset.h"
#include "runtime/cstring.h"
#include "runtime/cstdio.h"
#include "rw/rwcore_types.h"

static mkMoviePlayerData_t _mmp_data[2] = {0};

void mkMovieTexPlayerIdleUpdate(void) {
    int index;
    unsigned char anyPlaying;

    anyPlaying = 0;
    for (index = 0; index < 2; index++) {
        if (_mmp_data[index].movie != 0 && MovieIsPlaying(_mmp_data[index].movie) != 0) {
            anyPlaying = 1;
        }
    }
    if (anyPlaying == 1) {
        for (index = 0; index < 2; index++) {
            if (_mmp_data[index].movie != 0) {
                MovieUpdate(_mmp_data[index].movie);
            }
        }
    }
}

void mkMovieTexShutdown(int index) {
    mkMoviePlayerData_t* player;
    int screenCount;
    int screenIndex;
    void* screenPoly;
    RwTexture* savedTex;
    RwTexture* tex;

    if (index < 2) {
        player = &_mmp_data[index];
        if (player->movie != 0) {
            MovieDelete(player->movie);
            screenCount = player->screen_count;
            if (screenCount < 1) {
                screenCount = 1;
            }
            for (screenIndex = 0; screenIndex < screenCount; screenIndex++) {
                screenPoly = player->screen_poly[screenIndex];
                savedTex = player->saved_texture[screenIndex];
                tex = GetScreenPolyTexture(screenPoly);
                if (tex != savedTex) {
                    SetScreenPolyTexture(screenPoly, savedTex);
                }
            }
            MovieDeleteTexture(player->texture);
            memset(player, 0, sizeof(*player));
        }
    }
}

void movie_player_reset(void) {
    int index;

    for (index = 0; index < 2; index++) {
        mkMovieTexShutdown(index);
    }
    MovieShutdownSystem();
}

void mkMovieTexStop(int index) {
    mkMoviePlayerData_t* player;

    if (index < 2) {
        player = &_mmp_data[index];
        if (player->movie != 0) {
            MovieStop(player->movie);
        }
    }
}

mkMoviePlayerData_t* mkMovieTexFindData(mkMoviePlayerData_t* player, const char* name, int use_mfs) {
    void* block;
    int block_size;

    if (use_mfs != 0) {
        block = load_named_binary_block(GetArtSlot(), name, &block_size);
        if (block != 0) {
            sprintf(player->path, "MFS:%08x.%08x", block, block_size);
        } else {
            sprintf(player->path, "%s", name);
            return 0;
        }
    } else {
        sprintf(player->path, "%s", name);
    }
    return player;
}

void mkMovieTexPlay(int index, const char* name, int unused1, int unused2, int unused3, int use_mfs) {
    int screenCount;
    int screenIndex;
    void* screenPoly;
    mkMoviePlayerData_t* player;
    RwTexture* tex;
    RwTexture* texture;
    mkMoviePlayerData_t* playable;

    if (index < 2) {
        player = &_mmp_data[index];
        if (player->movie != 0) {
            screenCount = player->screen_count;
            if (screenCount < 1) {
                screenCount = 1;
            }
            screenIndex = 0;
            while (screenIndex < screenCount) {
                screenPoly = player->screen_poly[screenIndex];
                if (screenPoly != 0) {
                    texture = player->texture;
                    tex = GetScreenPolyTexture(screenPoly);
                    if (tex != texture) {
                        SetScreenPolyTexture(screenPoly, texture);
                    }
                }
                screenIndex++;
            }
            setMovieHeap(movie_heap);
            playable = mkMovieTexFindData(player, name, use_mfs);
            if (playable != 0) {
                MoviePlayModeSelect(player->movie, player->path);
            }
        }
    }
}

void mkMovieTexInit(int index, void* screen_poly, int width, int height) {
    mkMoviePlayerData_t* player;

    setMovieHeap(permanent_heap);
    if (index < 2) {
        player = &_mmp_data[index];
        if (player->movie == 0) {
            player->texture = MovieNewTexture(width, height);
            player->movie = MovieNewModeSelect(
                player->texture->raster, width, height);
            player->unk28 = -1;
            player->screen_count = 1;
            player->screen_poly[0] = screen_poly;
            player->saved_texture[0] = GetScreenPolyTexture(screen_poly);
        }
    }
}
