#include "game/konquest_items.h"
#include "game/konquest.h"

#include "game/nbc.h"
#include "game/plyrprofile.h"
#include "runtime/asset.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/utils.h"
#include "runtime/cstring.h"

#define konquest_items_string_base "\0" "0"

struct CommonProfileSave {
    char pad00[0x38];
    int kills;
    int fights_won;
    int fights_lost;
    int koins;
    int souls;
    int secrets;
};

struct KonquestProfileSave {
    char pad00[0x24];
    unsigned char flags_300[38];
    char pad4A[0x1E];
    int last_character_trained_with;
    unsigned char trained_characters[0x1C2];
    unsigned char konquest_bytes[0x18];
    unsigned char flags_200_a[25];
    unsigned char flags_200_b[25];
    unsigned char flags_200_c[25];
    unsigned char inventory_bits[];
};

struct KonquestPdata {
    char pad00[0x308];
    unsigned char pui_status_bits[];
};

extern struct CommonProfileSave* p1_profile_common;
extern struct KonquestProfileSave* p1_profile_konquest;
extern struct KonquestPdata* konquest_pdata;

#ifdef VERSION_GQNE5D
#define TRAINER_CHARACTER_COUNT 0x2C
#endif

#ifdef VERSION_SLUS_208_81
#define TRAINER_CHARACTER_COUNT 0x29
#endif

int get_last_character_trained_with(void) {
    int count;
    int character;
    int target;

    if (get_konq_profile_value(0, 0) != 0) {
        count = 0;
        character = -1;
        target = randu0(TRAINER_CHARACTER_COUNT) & 0xFFFF;
        while (count < target) {
            character++;
            if (character >= TRAINER_CHARACTER_COUNT) {
                character = 0;
            }
            if (is_mark_as_unlocked(&p1_profile, 1, character) != 0) {
                count++;
            }
        }
        if (character < 0) {
            return 0;
        }
        return character;
    }
    return p1_profile_konquest->last_character_trained_with;
}

void set_last_character_trained_with(int character) {
    p1_profile_konquest->last_character_trained_with = character;
}

const char* get_konq_profile_value_item_name(int index) {
    PuiItem* item;
    const char* result;
    unsigned int string_id;

    result = &konquest_items_string_base[0];
    if (index < 0 || index >= get_num_puis()) {
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0) {
        string_id = item->name_id;
        if (string_id != -1) {
            result = get_string_by_id(string_id | 0x30000);
        }
    }
    return result;
}

const char* get_konq_profile_value_item_description(int index) {
    PuiItem* item;
    const char* result;
    unsigned int string_id;

    result = &konquest_items_string_base[0];
    if (index < 0 || index >= get_num_puis()) {
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0) {
        string_id = item->desc_id;
        if (string_id != -1) {
            result = get_string_by_id(string_id | 0x30000);
        }
    }
    return result;
}

RwTexture* get_konq_profile_value_item_tga_alpha(int index) {
    PuiItem* item;
    RwTexture* result;

    result = 0;
    if (index < 0 || index >= get_num_puis()) {
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && strcmp(item->filename, &konquest_items_string_base[1]) != 0) {
        result = load_named_alpha_texture_from_slot(0x60025, item->filename);
    }
    return result;
}

RwTexture* get_konq_profile_value_item_tga(int index) {
    PuiItem* item;
    RwTexture* result;

    result = 0;
    if (index < 0 || index >= get_num_puis()) {
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && strcmp(item->filename, &konquest_items_string_base[1]) != 0) {
        result = load_named_tga_from_slot(0x60025, item->filename);
    }
    return result;
}

static int inventory_item_owned(int index) {
    int owned;

    if (index < 0 || index >= get_num_puis()) {
        return 0;
    }
    owned = get_u8_bit(p1_profile_konquest->inventory_bits, get_num_puis(), index);
    if (get_pui_item_at_inv_bit_index(index)->type != 1) {
        owned = 0;
    }
    return owned;
}

int find_next_item_in_inventory(int index) {
    int owned;

    if (index < -1 || index >= get_num_puis()) {
        return -1;
    }
    index++;
    while (index < get_num_puis()) {
        owned = inventory_item_owned(index);
        if (owned != 0) {
            return index;
        }
        index++;
    }
    return -1;
}

int get_number_items_in_inventory(void) {
    int count;
    int index;
    int owned;

    count = 0;
    for (index = 0; index < get_num_puis(); index++) {
        owned = inventory_item_owned(index);
        if (owned != 0) {
            count++;
        }
    }
    return count;
}

void add_to_konq_profile_value(int type, int value) {
    int current;

    switch (type) {
    case 1:
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 0:
    default:
#ifdef VERSION_GQNE5D
        return;
#endif
#ifdef VERSION_SLUS_208_81
        break;
#endif
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        current = get_konq_profile_value(type, 0);
        set_konq_profile_value(type, 0, current + value);
        break;
    }
}

int get_konq_profile_value(int type, int index) {
    int value;

    value = 0;
    switch (type) {
    case 0:
        if (index < 0) {
            break;
        }
        if (index >= 0x12C) {
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_300, 0x12C, index);
        break;
    case 1:
        break;
    case 2:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_a, 0xC8, index);
        break;
    case 3:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_b, 0xC8, index);
        break;
    case 4:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_c, 0xC8, index);
        break;
    case 5:
        if (index < 0) {
            break;
        }
        if (index >= 0x1C2) {
            break;
        }
        value = p1_profile_konquest->trained_characters[index];
        break;
    case 6:
        if (index < 0) {
            break;
        }
        if (index >= get_num_puis()) {
            break;
        }
        value = inventory_item_owned(index);
        break;
    case 7:
        value = p1_profile_common->kills;
        break;
    case 8:
        value = p1_profile_common->fights_won;
        break;
    case 9:
        value = p1_profile_common->fights_lost;
        break;
    case 10:
        value = p1_profile_common->koins;
        break;
    case 11:
        value = p1_profile_common->souls;
        break;
    case 12:
        value = p1_profile_common->secrets;
        break;
    case 13:
        if (index < 0) {
            break;
        }
        if (index >= 0x18) {
            break;
        }
        value = p1_profile_konquest->konquest_bytes[index];
        break;
    }
    return value;
}

void set_konq_profile_value(int type, int index, int value) {
    switch (type) {
    case 0:
        if (index < 0) {
            break;
        }
        if (index >= 0x12C) {
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_300, 0x12C, index, value);
        break;
    case 1:
    default:
        break;
    case 2:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_a, 0xC8, index, value);
        break;
    case 3:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_b, 0xC8, index, value);
        break;
    case 4:
        if (index < 0) {
            break;
        }
        if (index >= 0xC8) {
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_c, 0xC8, index, value);
        break;
    case 5:
        if (index < 0) {
            break;
        }
        if (index >= 0x1C2) {
            break;
        }
        if (value < 0) {
            break;
        }
        if (value >= 0xFF) {
            break;
        }
        p1_profile_konquest->trained_characters[index] = value;
        break;
    case 6:
        if (index < 0) {
            break;
        }
        if (index >= get_num_puis()) {
            break;
        }
        if (index < 0) {
            break;
        }
        if (index >= get_num_puis()) {
            break;
        }
        set_u8_bit(p1_profile_konquest->inventory_bits, get_num_puis(), index, value);
        break;
    case 7:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->kills = value;
        break;
    case 8:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->fights_won = value;
        break;
    case 9:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->fights_lost = value;
        break;
    case 10:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->koins = value;
        break;
    case 11:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->souls = value;
        break;
    case 12:
        if (value > 0xF423F) {
            value = 0xF423F;
        }
        p1_profile_common->secrets = value;
        break;
    case 13:
        if (index < 0) {
            break;
        }
        if (index >= 0x18) {
            break;
        }
        if (value < 0) {
            break;
        }
        if (value >= 0xFF) {
            break;
        }
        p1_profile_konquest->konquest_bytes[index] = value;
        break;
    }
}

void set_pui_status(PuiItem* item, int status) {
    int bit_index;

    bit_index = get_pui_inventory_bit_index(item);
    if (bit_index < 0 || bit_index >= get_num_puis()) {
        return;
    }
    set_u8_bit(konquest_pdata->pui_status_bits, get_num_puis(), bit_index, status);
}

int get_pui_status(PuiItem* item) {
    int bit_index;

    bit_index = get_pui_inventory_bit_index(item);
    if (bit_index < 0 || bit_index >= get_num_puis()) {
        return 0;
    }
    return get_u8_bit(konquest_pdata->pui_status_bits, get_num_puis(), bit_index);
}
