#include "game/konquest_items.h"
#include "game/konquest.h"
#include "game/konquest_pdata.h"
#include "game/konquest_save.h"

#include "game/nbc.h"
#include "game/plyr_globals.h"
#include "game/plyrprofile.h"
#include "runtime/asset.h"
#include "runtime/mk_cmdscript.h"
#include "runtime/utils.h"
#include "runtime/cstring.h"
#include "runtime/stripped_debug.h"


int get_last_character_trained_with(void) {
    int num_unlocked;
    int character;
    int target;

    if (get_konq_profile_value(0, 0) != 0) {
        num_unlocked = 0;
        character = -1;
        target = randu0(PLYR_CHARACTER_COUNT);
        while (num_unlocked < target) {
            character++;
            if (character >= PLYR_CHARACTER_COUNT) {
                character = 0;
            }
            if (is_mark_as_unlocked(&p1_profile, 1, character) != 0) {
                num_unlocked++;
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
    const char* result = "";
    KonquestPuiDefinition* item = 0;

    if (index < 0 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && item->name_id != -1) {
        result = get_string_by_id(item->name_id | 0x30000);
    }
    return result;
}

const char* get_konq_profile_value_item_description(int index) {
    const char* result = "";
    KonquestPuiDefinition* item = 0;

    if (index < 0 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && item->desc_id != -1) {
        result = get_string_by_id(item->desc_id | 0x30000);
    }
    return result;
}

RwTexture* get_konq_profile_value_item_tga_alpha(int index) {
    KonquestPuiDefinition* item;
    RwTexture* result;

    result = 0;
    if (index < 0 || index >= get_num_puis()) {
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && strcmp(item->award_art_name, "0") != 0) {
        result = load_named_alpha_texture_from_slot(0x60025, item->award_art_name);
    }
    return result;
}

RwTexture* get_konq_profile_value_item_tga(int index) {
    RwTexture* result = 0;
    KonquestPuiDefinition* item = 0;

    if (index < 0 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return result;
    }
    item = get_pui_item_at_inv_bit_index(index);
    if (item != 0 && strcmp(item->award_art_name, "0") != 0) {
        result = load_named_tga_from_slot(0x60025, item->award_art_name);
    }
    return result;
}

static int get_item_in_inventory(int index) {
    KonquestPuiDefinition* definition;
    int owned = 0;

    if (index < 0 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    owned = get_u8_bit(p1_profile_konquest->inventory_bits, get_num_puis(), index);
    definition = get_pui_item_at_inv_bit_index(index);
    if (definition->type != 1) {
        owned = 0;
    }
    return owned;
}

static void set_item_in_inventory(int index, int value) {
    if (index < 0 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    set_u8_bit(p1_profile_konquest->inventory_bits, get_num_puis(), index, value);
}

int find_next_item_in_inventory(int index) {
    int next = -1;

    if (index < -1 || index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return next;
    }
    for (next = index + 1; next < get_num_puis(); next++) {
        if (get_item_in_inventory(next) != 0) {
            return next;
        }
    }
    next = -1;
    return next;
}

int get_number_items_in_inventory(void) {
    int count = 0;
    int index = 0;

    for (index = 0; index < get_num_puis(); index++) {
        if (get_item_in_inventory(index) != 0) {
            count++;
        }
    }
    return count;
}

void add_to_konq_profile_value(int type, int value) {
    int current = 0;

    switch (type) {
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        current = get_konq_profile_value(type, 0);
        set_konq_profile_value(type, 0, current + value);
        break;
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        STRIPPED_DEBUG_STATEMENT();
        break;
    default:
        STRIPPED_DEBUG_STATEMENT();
        break;
    }
}

int get_konq_profile_value(int type, int index) {
    int value = 0;

    switch (type) {
    case 0:
        if (index < 0 || index >= 300) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_300, 300, index);
        break;
    case 2:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_a, 200, index);
        break;
    case 3:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_b, 200, index);
        break;
    case 4:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = get_u8_bit(p1_profile_konquest->flags_200_c, 200, index);
        break;
    case 5:
        if (index < 0 || index >= (int)sizeof(p1_profile_konquest->trained_characters)) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = p1_profile_konquest->trained_characters[index];
        break;
    case 6:
        if (index < 0 || index >= get_num_puis()) {
            STRIPPED_DEBUG_STATEMENT();
        } else {
            value = get_item_in_inventory(index);
        }
        break;
    case 7:
        value = p1_profile_common->koins[0];
        break;
    case 8:
        value = p1_profile_common->koins[1];
        break;
    case 9:
        value = p1_profile_common->koins[2];
        break;
    case 10:
        value = p1_profile_common->koins[3];
        break;
    case 11:
        value = p1_profile_common->koins[4];
        break;
    case 12:
        value = p1_profile_common->koins[5];
        break;
    case 13:
        if (index < 0 || index >= (int)sizeof(p1_profile_konquest->konquest_bytes)) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        value = p1_profile_konquest->konquest_bytes[index];
        break;
    default:
        STRIPPED_DEBUG_STATEMENT();
        break;
    }
    return value;
}

void set_konq_profile_value(int type, int index, int value) {
    switch (type) {
    case 0:
        if (index < 0 || index >= 300) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_300, 300, index, value);
        break;
    case 2:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_a, 200, index, value);
        break;
    case 3:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_b, 200, index, value);
        break;
    case 4:
        if (index < 0 || index >= 200) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        set_u8_bit(p1_profile_konquest->flags_200_c, 200, index, value);
        break;
    case 5:
        if (index < 0 || index >= (int)sizeof(p1_profile_konquest->trained_characters)) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        if (value < 0 || value >= 0xFF) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        p1_profile_konquest->trained_characters[index] = value;
        break;
    case 6:
        if (index < 0 || index >= get_num_puis()) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        set_item_in_inventory(index, value);
        break;
    case 7:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[0] = value;
        break;
    case 8:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[1] = value;
        break;
    case 9:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[2] = value;
        break;
    case 10:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[3] = value;
        break;
    case 11:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[4] = value;
        break;
    case 12:
        if (value > 999999) {
            value = 999999;
        }
        p1_profile_common->koins[5] = value;
        break;
    case 13:
        if (index < 0 || index >= (int)sizeof(p1_profile_konquest->konquest_bytes)) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        if (value < 0 || value >= 0xFF) {
            STRIPPED_DEBUG_STATEMENT();
            break;
        }
        p1_profile_konquest->konquest_bytes[index] = value;
        break;
    default:
        STRIPPED_DEBUG_STATEMENT();
        break;
    }
}

void set_pui_status(KonquestPuiDefinition* item, int status) {
    int bit_index;

    bit_index = get_pui_inventory_bit_index(item);
    if (bit_index < 0 || bit_index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return;
    }
    set_u8_bit(konquest_pdata->pui_inventory_bits, get_num_puis(), bit_index, status);
}

int get_pui_status(KonquestPuiDefinition* item) {
    int bit_index;

    bit_index = get_pui_inventory_bit_index(item);
    if (bit_index < 0 || bit_index >= get_num_puis()) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    return get_u8_bit(konquest_pdata->pui_inventory_bits, get_num_puis(), bit_index);
}
