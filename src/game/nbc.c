#include "game/nbc.h"
#include "platform/gcmcardmsg.h"
#include "platform/io.h"
#include "runtime/utils.h"

struct TextTableInfo {
    const char* (*strings)[NBC_LANGUAGE_COUNT];
    int count;
};

const char* nbc_general_text[][NBC_LANGUAGE_COUNT] = {
#include "game/nbc_general_text.inc"
};

struct TextTableInfo text_table_info[] = {
    {gc_mc_msg_text, sizeof(gc_mc_msg_text) / sizeof(gc_mc_msg_text[0])},
    {nbc_general_text, sizeof(nbc_general_text) / sizeof(nbc_general_text[0])},
};

void set_u8_bit(unsigned char* bits, int num_bits, int bit, int value) {
    unsigned int idx;
    unsigned int mask;

    if (bit == -1) {
        return;
    }
    if (bit >= num_bits || bit < 0) {
        return;
    }
    idx = (unsigned int)bit >> 3;
    mask = 1U << ((unsigned int)bit & 7);
    if (value != 0) {
        bits[idx] = bits[idx] | mask;
    } else {
        bits[idx] = bits[idx] & ~mask;
    }
}

int get_u8_bit(unsigned char* bits, int num_bits, int bit) {
    unsigned int idx;
    unsigned int mask;

    if (bit == -1) {
        return 0;
    }
    if (bit >= num_bits || bit < 0) {
        return 0;
    }
    idx = (unsigned int)bit >> 3;
    mask = bit & 7;
    mask = 1U << mask;
    return (mask & bits[idx]) != 0;
}

const char* nbc_find_text(int index, int table) {
    int language;
    const char* (*strings)[NBC_LANGUAGE_COUNT];

    if (table < 0 || (unsigned int)table >= sizeof(text_table_info) / sizeof(text_table_info[0])) {
        return " ";
    }
    if (index < 0 || index >= text_table_info[table].count) {
        return " ";
    }
    language = get_language();
    if (language == 5) {
        language = 0;
    }
    if (language < 0 || language >= NBC_LANGUAGE_COUNT) {
        return " ";
    }
    strings = text_table_info[table].strings;
    return strings[index][language];
}

int nbc_get_language(void) {
    int language;

    language = get_language();
    if (language == 5) {
        language = 0;
    }
    return language;
}

void eat_switch_action(int player, int action) {
    if (player == -1) {
        return;
    }
    switch (action) {
    case 2:
        eat_switch_edge(player, 6);
        break;
    case 0:
        eat_switch_edge(player, 6);
        eat_switch_edge(player, 11);
        break;
    case 1:
        eat_switch_edge(player, 7);
        break;
    case 3:
        eat_switch_edge(player, 5);
        break;
    }
}

int check_switch_action(int player, int action) {
    if (player == -1) {
        return 0;
    }
    switch (action) {
    case 2:
        if (check_switch_edge(player, 6)) {
            return 1;
        }
        break;
    case 0:
        if (check_switch_edge(player, 6) || check_switch_edge(player, 11)) {
            return 1;
        }
        break;
    case 1:
        if (check_switch_edge(player, 7)) {
            return 1;
        }
        break;
    case 3:
        if (check_switch_edge(player, 5)) {
            return 1;
        }
        break;
    }
    return 0;
}
