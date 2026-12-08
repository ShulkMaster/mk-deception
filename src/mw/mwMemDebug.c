#include "mw/mwMemDebug.h"

#include "mw/mwMemPlatform.h"

static void fn_stub1(void) {
    MEMPRINT("\n");
    MEMPRINT("*****************************************************************\n");
    MEMPRINT("   Heap Name           : %s\n");
    MEMPRINT("           Top Address : 0x%08x  \n");
    MEMPRINT("        Bottom Address : 0x%08x  \n");
    MEMPRINT("         Allocated Mem : %08d bytes 0x%08x  \n");
    MEMPRINT("         Peak Mem Size : %08d bytes 0x%08x  \n");
    MEMPRINT("      Current Mem Size : %08d bytes 0x%08x  \n");
    MEMPRINT("  Allocated Num Blocks : %d  [ used: %d || free: %d || to be freed: %d ]\n");
    MEMPRINT("      Peak Num Mallocs : %u\n");
    MEMPRINT("   Current Num Mallocs : %u\n");
    MEMPRINT("        Overflow Status: %s\n");
    MEMPRINT("FALSE");
    MEMPRINT("TRUE");
    MEMPRINT(" NUM of Free Blocks   : %d\n");
    MEMPRINT(" Max Size Free Blocks : %d\n");
}

static void fn_stub2(void) {
    MEMPRINT("=> DumpHeapFreeList(%s) ...\n");
    MEMPRINT("          Size           Start(freeHdr)    End(freeHdr+data)\n");
    MEMPRINT(" ----------------------+-----------------+-------------------------\n");
    MEMPRINT(" %8.2fK  0x%08x   0x%08p       0x%08p\n");
}

static void fn_stub3(void) {
    MEMPRINT("*********************************************************************************************\n");
    MEMPRINT("=> Function DumpHeapUsedFree(%s)  ...............\n");
    MEMPRINT("    Type            Size                  Start(Hdr)    End(Hdr+data+struct)\n");
    MEMPRINT(" ----------+------------------------+-----------------+-------------------------\n");
    MEMPRINT(" %s        %08d  0x%08x   0x%08x   0x%08x   \n");
    MEMPRINT("FREE");
    MEMPRINT(" %s        %08d  0x%08x   0x%08x   0x%08x  \n");
    MEMPRINT("USED");
}

static void fn_stub4(void) {
    MEMPRINT("memDebugHeapTagSummary() is unavaible with MEM_DEBUG_BUILD disabled!\n");
    MEMPRINT("memDebugVerifyHdrFtr() is unavailable with MEM_DEBUG_BUILD disabled!\n");
    MEMPRINT("memDebugVerifyMemSize() is unavailable with MEM_DEBUG_BUILD disabled!\n");
}

static void fn_stub5(void) {
    MEMPRINT("*************************************************************\n");
    MEMPRINT("   Total Memory\n");
    MEMPRINT("   Total Reserved Mem  : %08d bytes 0x%08x  \n");
    MEMPRINT("   Peak Used Mem       : %08d bytes 0x%08x  \n");
    MEMPRINT("   Current Used Mem    : %08d bytes 0x%08x  \n");
    MEMPRINT("   Current Free Mem    : %08d bytes 0x%08x  \n");
    MEMPRINT("   Peak Num Mallocs    :  %d\n");
    MEMPRINT("   Current Num Mallocs :  %d\n");
}

static void fn_stub6(void) {
    MEMPRINT("memDebugGetTagMemSize() is unavailable with MEM_DEBUG_BUILD disabled!\n");
    MEMPRINT("memDebugHeapTag() is unavailable with MEM_DEBUG_BUILD disabled!\n");
}

void memDebugHeap(struct _mwMemHeap* heap) {
    MEMPRINT("memDebugHeap() is unavailable with MEM_DEBUG_BUILD disabled!\n");
}
