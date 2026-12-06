#ifndef KONQUEST_ITEMS_H
#define KONQUEST_ITEMS_H

typedef struct RwTexture RwTexture;

typedef struct KonquestPuiDefinition KonquestPuiDefinition;

KonquestPuiDefinition* get_pui_item_at_inv_bit_index(int index);
int get_last_character_trained_with(void);
void set_last_character_trained_with(int character);
const char* get_konq_profile_value_item_name(int index);
const char* get_konq_profile_value_item_description(int index);
RwTexture* get_konq_profile_value_item_tga_alpha(int index);
RwTexture* get_konq_profile_value_item_tga(int index);
int find_next_item_in_inventory(int index);
int get_number_items_in_inventory(void);
void add_to_konq_profile_value(int type, int value);
int get_konq_profile_value(int type, int index);
void set_konq_profile_value(int type, int index, int value);
void set_pui_status(KonquestPuiDefinition* item, int status);
int get_pui_status(KonquestPuiDefinition* item);

#endif
