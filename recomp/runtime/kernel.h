// Hand-written replacements for functions that use CPU control instructions.
// N64Recomp skips these (see [patches] ignored in fatfurwa.toml), so the runtime provides them
// (runtime/kernel.cpp). tools/find_kernel_funcs.py lists which functions need this.
#ifndef FATFURWA_KERNEL_H
#define FATFURWA_KERNEL_H

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// Game code
void func_800080B0(uint8_t* rdram, recomp_context* ctx); // exception handler (copied to 0x80000180)
void func_800083A0(uint8_t* rdram, recomp_context* ctx); // FPU control + cache mode
void func_800083D4(uint8_t* rdram, recomp_context* ctx); // invalidate caches + set cache mode
void func_80008450(uint8_t* rdram, recomp_context* ctx); // flush data cache
void func_80008494(uint8_t* rdram, recomp_context* ctx); // flush instruction cache
void func_800084BC(uint8_t* rdram, recomp_context* ctx); // cache mode + data cache flush
void func_800085A0(uint8_t* rdram, recomp_context* ctx); // crash screen
void func_80009BF0(uint8_t* rdram, recomp_context* ctx); // write a TLB entry
void func_80009CC0(uint8_t* rdram, recomp_context* ctx); // random number generator (reads Count)

// The interrupt dispatcher the exception handler calls (translated as usual; hw_events calls it).
void func_80008CA0(uint8_t* rdram, recomp_context* ctx);

// Wrapped, not replaced (fatfurwa.toml: renamed): the original is func_800641C4_recomp.
void func_800641C4(uint8_t* rdram, recomp_context* ctx); // copy the working settings into the saved copy
void func_800641C4_recomp(uint8_t* rdram, recomp_context* ctx);

// BIOS service routines
void func_9FC08100(uint8_t* rdram, recomp_context* ctx); // write a TLB entry
void func_9FC09300(uint8_t* rdram, recomp_context* ctx); // cache mode + TLB setup + fb control
void func_9FC09B04(uint8_t* rdram, recomp_context* ctx); // set cache mode
void func_9FC09B24(uint8_t* rdram, recomp_context* ctx); // flush caches + set cache mode

#ifdef __cplusplus
}
#endif

#endif
