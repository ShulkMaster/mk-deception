#ifndef MK_CMDSCRIPT_H
#define MK_CMDSCRIPT_H

typedef struct MkFileEntry MkFileEntry;
typedef struct MkFileInfo MkFileInfo;
#include "runtime/mk_cmdscript_stack.h"
#include "runtime/mk_proc.h"

typedef struct ScriptTableDef {
    char* name;
    unsigned int is_internal;
    int data_index;
    unsigned int row_count;
} ScriptTableDef;

typedef struct ScriptFuncDef {
    int name_offset;
    int code_offset;
    unsigned int attrs_id;
} ScriptFuncDef;

typedef struct LoadBgndCtx LoadBgndCtx;

typedef struct ScriptSlot {
    char name[0x40];
    int slot_index;
    unsigned int func_count;
    unsigned int name_section_size;
    unsigned int string_limit;
    unsigned int schema_section_size;
    unsigned int bytecode_size;
    unsigned int table_count;
    unsigned int load_size;
    unsigned int max_table;
    int data_words;
    ScriptTableDef* table_defs;
    unsigned int* table_data;
    int tables_fixed_up;
    ScriptFuncDef* func_defs;
    char* string_reloc;
    unsigned int string_base;
    unsigned int table_schema_base;
    void* load_buf;
    unsigned int* bytecode;
    unsigned int* bytecode_end;
    LoadBgndCtx* load_ctx;
    MkPtr* pdata_list;
} ScriptSlot;

typedef struct ScriptSlotEntry {
    int state;
    MkFileInfo* file_info;
    const MkFileEntry* file;
    void* async_req;
    ScriptSlot body;
} ScriptSlotEntry;

typedef union ScriptRawArg {
    int i;
    unsigned int u;
    float f;
    void* pointer;
} ScriptRawArg;

typedef struct ScriptRawArgs {
    unsigned int header;
    ScriptRawArg slots[24];
} ScriptRawArgs;

typedef enum CmdScriptReg {
    CMDSCRIPT_R0,
    CMDSCRIPT_R1,
    CMDSCRIPT_R2,
    CMDSCRIPT_R3,
    CMDSCRIPT_R4,
    CMDSCRIPT_R5,
    CMDSCRIPT_R6,
    CMDSCRIPT_R7,
    CMDSCRIPT_R8,
    CMDSCRIPT_R9,
    CMDSCRIPT_R10,
    CMDSCRIPT_R11,
    CMDSCRIPT_R12,
    CMDSCRIPT_R13,
    CMDSCRIPT_REG_COUNT
} CmdScriptReg;

typedef enum CmdScriptOp {
    CMDSCRIPT_OP_ADD = 0,
    CMDSCRIPT_OP_SUB = 1,
    CMDSCRIPT_OP_MUL = 2,
    CMDSCRIPT_OP_DIV = 3,
    CMDSCRIPT_OP_MOD = 4,
    CMDSCRIPT_OP_AND = 5,
    CMDSCRIPT_OP_OR = 6,
    CMDSCRIPT_OP_SHL = 7,
    CMDSCRIPT_OP_SHR = 8,
    CMDSCRIPT_OP_LOGICAL_AND = 12,
    CMDSCRIPT_OP_LOGICAL_OR = 13,
    CMDSCRIPT_OP_NE = 14,
    CMDSCRIPT_OP_EQ = 15,
    CMDSCRIPT_OP_GT = 16,
    CMDSCRIPT_OP_GE = 17,
    CMDSCRIPT_OP_LT = 18,
    CMDSCRIPT_OP_LE = 19
} CmdScriptOp;

typedef struct CmdScript {
    MkHdr hdr;
    ScriptSlot* mko;
    char* func_name;
    int arg_word_count;
    unsigned int* pc;
    unsigned int* prev_pc;
    ScriptRawArgs* arg_header;
    int state;
    void* attrs_table;
    int unk28;
    ScriptRawArg registers[CMDSCRIPT_REG_COUNT];
    CmdScriptStackFrame stack_mem[4];
    CmdScriptStackFrame* stack_sp;
    CmdScriptStackFrame* stack_end;
    MkProcEntryFn continuation;
} CmdScript;

typedef struct OneShotScriptPdata {
    MkHdr hdr;
    ScriptSlot* script;
    unsigned int func_index;
} OneShotScriptPdata;

typedef struct ScriptProcPdata {
    MkHdr hdr;
    unsigned int func_index;
    ScriptSlot* script;
} ScriptProcPdata;

extern CmdScript* active_cmdscript;
extern ScriptRawArgs* current_args;
extern CmdScript global_script_interpreter;

void one_shot_script_func(ScriptSlot* script, unsigned int function, int wait);

void load_string_bank_async(unsigned int bank, char* name);
void load_string_bank(unsigned int bank, const char* name);
#ifdef __cplusplus
extern "C"
#endif
char* get_string_by_id(unsigned int id);
void cmdscript_reset_stack(void);
void cmdscript_step_backward(void);
unsigned int get_script_stack_depth(void);
void push_script_stack_frame(int keep_alive);
void register_c_table(const char* name, void* table);
void parse_args(const char* fmt, ...);
char* get_script_string_arg(int index);
void* get_function_attributes_table(ScriptSlot* slot, int func_index);
void* get_data_table_by_name(const char* name);
int get_script_function_by_name(ScriptSlot* slot, const char* name);
unsigned int check_script_function_exists(ScriptSlot* slot, const char* name);
char* get_name_of_table_by_pointer(ScriptSlot* slot, void* table);
char* get_name_of_table(ScriptSlot* slot, unsigned int index);
unsigned int get_table_index_by_pointer(ScriptSlot* slot, void* table);
int get_row_count_for_table_by_pointer(ScriptSlot* slot, void* table);
unsigned int get_row_count_for_table(ScriptSlot* slot, unsigned int index);
void* get_data_table(ScriptSlot* slot, unsigned int index);
void cmdscript_execute(ScriptSlot* slot);
void cmdscript_setup_execution(ScriptSlot* slot, unsigned int func_index);

#define CMDSCRIPT_RUN_FUNCTION(script, function) \
    do { \
        cmdscript_setup_execution(script, function); \
        cmdscript_execute(script); \
    } while (0)

#define CMDSCRIPT_CALL_PLAYER_FUNCTION(script, function) \
    do { \
        cmdscript_reset_stack(); \
        cmdscript_setup_execution(script, function); \
        call_player_script_function(script); \
    } while (0)

void cmdscript_set_parameters(CmdScript* script, unsigned int count, ...);
float call_player_script_function(ScriptSlot* slot);
void cmdscript_unload(ScriptSlot* slot);
void vdestroy_cmdscript(CmdScript* script);
void unload_script(int slot_index);
ScriptSlot* cmdscript_loadfile_language_by_name_async(int language, char* name);
ScriptSlot* cmdscript_loadfile_language_by_name(int language, const char* name);
ScriptSlot* cmdscript_loadfile_by_name(int language, const char* name);
ScriptSlot* cmdscript_loadfile_language_async(int language, MkFileInfo* file_info);
ScriptSlot* cmdscript_loadfile_language(int language, MkFileInfo* file_info);
ScriptSlot* cmdscript_loadfile(int slot_index, MkFileInfo* file_info);
ScriptSlot* cmdscript_finish_load(int slot_index);
void deactivate_cmdscript(void);
void activate_cmdscript(void);
#ifdef __cplusplus
extern "C"
#endif
void set_process_as_scriptable(MkProc* proc);
#ifdef __cplusplus
extern "C"
#endif
CmdScript* get_cmdscript_for_proc(MkProc* proc);
CmdScript* alloc_cmdscript(void);

void script_system_reset(void);
void init_cmdscript_system(void);

#endif
