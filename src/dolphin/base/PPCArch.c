#include "dolphin/base/PPCArch.h"
#include "runtime/asm_sequences.inc"

asm u32 PPCMfmsr(void) {
    SEQ_PPCMfmsr();
}

asm void PPCMtmsr(u32 value) {
    SEQ_PPCMtmsr();
}

asm u32 PPCMfhid0(void) {
    SEQ_PPCMfhid0();
}

asm void PPCMthid0(u32 value) {
    SEQ_PPCMthid0();
}

asm u32 PPCMfl2cr(void) {
    SEQ_PPCMfl2cr();
}

asm void PPCMtl2cr(u32 value) {
    SEQ_PPCMtl2cr();
}

__declspec(weak) asm void PPCMtdec(u32 value) {
    SEQ_PPCMtdec();
}

asm void PPCSync(void) {
    SEQ_PPCSync();
}

__declspec(weak) asm void PPCHalt(void) {
    SEQ_PPCHalt();
}

asm void PPCMtmmcr0(u32 value) {
    SEQ_PPCMtmmcr0();
}

asm void PPCMtmmcr1(u32 value) {
    SEQ_PPCMtmmcr1();
}

asm void PPCMtpmc1(u32 value) {
    SEQ_PPCMtpmc1();
}

asm void PPCMtpmc2(u32 value) {
    SEQ_PPCMtpmc2();
}

asm void PPCMtpmc3(u32 value) {
    SEQ_PPCMtpmc3();
}

asm void PPCMtpmc4(u32 value) {
    SEQ_PPCMtpmc4();
}

asm u32 PPCMffpscr(void) {
    SEQ_PPCMffpscr();
}

asm void PPCMtfpscr(u32 value) {
    SEQ_PPCMtfpscr();
}

asm u32 PPCMfhid2(void) {
    SEQ_PPCMfhid2();
}

asm void PPCMthid2(u32 value) {
    SEQ_PPCMthid2();
}

asm u32 PPCMfwpar(void) {
    SEQ_PPCMfwpar();
}

asm void PPCMtwpar(u32 value) {
    SEQ_PPCMtwpar();
}

void PPCDisableSpeculation(void)
{
    PPCMthid0(PPCMfhid0() | 0x200);
}

asm void PPCSetFpNonIEEEMode(void) {
    SEQ_PPCSetFpNonIEEEMode();
}
