#ifndef MK_CMDSCRIPT_STACK_H
#define MK_CMDSCRIPT_STACK_H

typedef struct CmdScriptStackFrame {
    unsigned int* return_pc;
    int keep_alive;
    unsigned int* saved_prev_pc;
    int args[17];
} CmdScriptStackFrame;

#endif
