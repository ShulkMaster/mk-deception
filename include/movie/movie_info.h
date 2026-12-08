#ifndef MOVIE_INFO_H
#define MOVIE_INFO_H

#define MOVIE_ID_INTRO 4
#define MOVIE_ID_TITLE 0x29
#define MOVIE_ID_MIDWAY_LOGO 0x2A
#define MOVIE_ID_QUAD 0x2B
#define MOVIE_ID_TITLE_ALT 0x2C
#define MOVIE_ID_MAX 0x2C
#define MOVIE_INFO_COUNT 45

typedef struct MovieInfoEntry {
    const char* path;
    int width;
    int height;
    const char* ws_path;
    int ws_width;
    int ws_height;
    unsigned int play_type;
    int tex_extra;
} MovieInfoEntry;

extern MovieInfoEntry movie_info[MOVIE_INFO_COUNT];

#endif
