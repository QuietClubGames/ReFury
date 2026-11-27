// Hand-written versions of the game functions that use CPU control instructions N64Recomp can't
// translate (listed as "ignored" in fatfurwa.toml; tools/find_kernel_funcs.py finds them). Each one
// mirrors the original MIPS code, quoted in the comments. Addresses are for Fatal Fury: Wild Ambition
// rev. A (MAME set fatfurwa). The game's code is laid out like Buriki One's, and so are most of these.
#include <cstdio>
#include "kernel.h"
#include "hw.h"

extern "C" {

// 800080B0: the exception handler. The entry code copies it to the CPU's vector at 0x80000180. It pushes
// 0x48 bytes and saves Status, EPC, Cause, hi and lo; for an interrupt (ExcCode 0) it calls the
// dispatcher 0x80008CA0 and returns with eret; ExcCode 9 (break) goes to the BIOS (0xBFC00000), anything
// else to the crash screen 0x800085A0. Interrupts are delivered by the runtime instead (hw_events in
// hw.cpp does the interrupt path by hand), so reaching this means something went wrong.
void func_800080B0(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    hw_fatal("the game called its exception handler directly (func_800080B0). ra=%08X sp=%08X",
             (uint32_t)ctx->r31, (uint32_t)ctx->r29);
}

// 800083A0: set the FPU control register to 0x01000000 (FS: flush denormals to zero) and the cache mode
// in Config (K0 = 3, cacheable).
//   ctc1 0x01000000,$31 ; Config = (Config & ~0x3F) | 0x23
// The BIOS already leaves FPU control at 0x01000000 and caches don't exist here: nothing to do.
// (at is saved and restored on the stack by the original.)
void func_800083A0(uint8_t* rdram, recomp_context* ctx) { (void)rdram; (void)ctx; }

// 800083D4: invalidate the instruction cache (16 KB from 0x80000000, `cache 0`), set the cache mode in
// Config (K0 = 2, uncached), then invalidate the data cache (8 KB, `cache 1`). t0-t2 are saved and
// restored. Nothing to do.
void func_800083D4(uint8_t* rdram, recomp_context* ctx) { (void)rdram; (void)ctx; }

// 80008450: write back and invalidate the data cache (8 KB from 0x80000000, `cache 1`). t0-t2 are saved
// and restored. Nothing to do.
void func_80008450(uint8_t* rdram, recomp_context* ctx) { (void)rdram; (void)ctx; }

// 80008494: invalidate 16 KB of instruction cache from 0x80300000 (`cache 0`). It does not save t0-t2,
// so it leaves t0 = t1 = 0x80304000 and t2 = 0x20.
void func_80008494(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r8 = (gpr)(int32_t)0x80304000u;
    ctx->r9 = (gpr)(int32_t)0x80304000u;
    ctx->r10 = 0x20;
}

// 800084BC: set Config K0 = 2 (uncached), then write back and invalidate 8 KB of data cache from
// 0x80380000. It does not save t0-t2, so it leaves t0 = t1 = 0x80382000 and t2 = 0x10.
void func_800084BC(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r8 = (gpr)(int32_t)0x80382000u;
    ctx->r9 = (gpr)(int32_t)0x80382000u;
    ctx->r10 = 0x10;
}

// 800085A0: the game's crash screen (reached from the exception handler). It saves every register,
// reads Cause, Status, EPC and FPU control, and shows a register dump.
void func_800085A0(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    hw_fatal("the game called its crash handler (func_800085A0). ra=%08X sp=%08X",
             (uint32_t)ctx->r31, (uint32_t)ctx->r29);
}

// 80009BF0: write one TLB entry (the same routine as Buriki One's 800C5C90).
//   a0 = index, a1 = page mask, a2 = virtual address (EntryHi, masked to 0xFFFFE000),
//   a3 = physical address of the even page, [sp+0x10] = physical address of the odd page.
//   EntryLo = ((phys >> 6) & 0x07FFFFC0) + 0x17. It leaves t8, t9 and t0 changed.
void func_80009BF0(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const uint32_t phys1 = (uint32_t)MEM_W(0x10, ctx->r29);
    hw_tlb_write((uint32_t)ctx->r4, (uint32_t)ctx->r5, (uint32_t)ctx->r6 & 0xFFFFE000u,
                 (uint32_t)ctx->r7, phys1);
    ctx->r24 = (gpr)(int32_t)((uint32_t)ctx->r6 & 0xFFFFE000u);         // t8
    ctx->r25 = (gpr)(int32_t)0x07FFFFC0u;                                // t9
    ctx->r8 = (gpr)(int32_t)(((phys1 >> 6) & 0x07FFFFC0u) + 0x17u);      // t0
    ctx->r7 = (gpr)(int32_t)((((uint32_t)ctx->r7 >> 6) & 0x07FFFFC0u) + 0x17u);   // a3
}

// 80009CC0: random number generator (the same as Buriki One's 800C5D30, at other addresses).
//   mfc0 t3,Count ; sw t3,-0x7790(gp) ; lhu v0,-0x778C(gp) ; lw v1,-0x7790(gp)
//   v1 = (v0 + v1) & 0xFF ; v1 = lbu table[0x800768A0 + v1] ; v0 ^= v1 ; sh v0,-0x778C(gp)
//   return v0 & 0xFF
void func_80009CC0(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const uint32_t count = hw_cop0_count();
    ctx->r11 = (gpr)(int32_t)count;
    MEM_W(-0x7790, ctx->r28) = count;
    ctx->r2 = MEM_HU(-0x778C, ctx->r28);
    ctx->r3 = MEM_W(-0x7790, ctx->r28);
    ctx->r3 = (gpr)(int32_t)(uint32_t)(ctx->r2 + ctx->r3) & 0xFF;
    ctx->r1 = (gpr)(int32_t)(0x80070000u + (uint32_t)ctx->r3);
    ctx->r3 = MEM_BU(0x68A0, ctx->r1);
    ctx->r2 = ctx->r2 ^ ctx->r3;
    MEM_H(-0x778C, ctx->r28) = ctx->r2;
    ctx->r2 = ctx->r2 & 0xFF;
}

// ---- BIOS service routines (BIOS 0x8000+, called through the RAM copy at 0x80004000) ----

// 9FC08100: write a TLB entry. a0 = virtual address (EntryHi), a1 = physical address of the
// even page (odd page = a1 + 16 MB), a2 = index, a3 = page mask.
//   EntryLo0 = (a1 >> 6) | 0x17 ; EntryLo1 = EntryLo0 + 0x40000
void func_9FC08100(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    uint32_t phys0 = (uint32_t)ctx->r5 & ~0xFFFu;
    ctx->r8 = (gpr)(int32_t)(uint32_t)ctx->r4;      // leaves t0 = a0, as the original does
    ctx->r10 = 0x40000;                              // t2
    hw_tlb_write((uint32_t)ctx->r6, (uint32_t)ctx->r7, (uint32_t)ctx->r4, phys0, phys0 + 0x01000000u);
}

// 9FC09300: turn caches on (Config, no-op here), map 4 TLB pairs, then write the
// framebuffer control bytes at 0xD0000000 = 01, [2] = 00, [3] = 02. Returns via t1 = ra.
void func_9FC09300(uint8_t* rdram, recomp_context* ctx) {
    gpr ra = ctx->r31;
    ctx->r9 = ra;                                    // t1
    ctx->r23 = 8;                                    // s7
    struct { uint32_t va, pa, index; } maps[] = {
        {0xC0000000u, 0x20000000u, 0}, {0xD0000000u, 0x30000000u, 1},
        {0xE0000000u, 0x60000000u, 4}, {0x60000000u, 0xC0000000u, 7},
    };
    for (auto& m : maps) {
        ctx->r4 = (gpr)(int32_t)m.va; ctx->r5 = (gpr)(int32_t)m.pa;
        ctx->r6 = m.index;            ctx->r7 = 0x01FFE000;
        func_9FC08100(rdram, ctx);
    }
    ctx->r12 = 2; ctx->r10 = (gpr)(int32_t)0xD0000000u; ctx->r11 = 1;
    MEM_B(0, ctx->r10) = 1;
    MEM_B(2, ctx->r10) = 0;
    MEM_B(3, ctx->r10) = 2;
    ctx->r31 = ra;
}

// 9FC09B04: set the cache mode in Config. Caches don't exist in the recomp: nothing to do.
void func_9FC09B04(uint8_t* rdram, recomp_context* ctx) { (void)rdram; (void)ctx; }

// 9FC09B24: invalidate/write back both caches, set the cache mode. Nothing to do.
void func_9FC09B24(uint8_t* rdram, recomp_context* ctx) { (void)rdram; (void)ctx; }

// 800641C4 (renamed in fatfurwa.toml): copies the game's working settings into the RAM copy of its save memory,
// among them the select screen's roster byte. With "Unlock Li Xiangfei" on, that byte is the saved value while
// it runs, so the unlock never goes into the save memory (hw.cpp, "Unlock Li Xiangfei").
void func_800641C4_recomp(uint8_t* rdram, recomp_context* ctx);
void func_800641C4(uint8_t* rdram, recomp_context* ctx) {
    hw_unlock_saving(true);
    func_800641C4_recomp(rdram, ctx);
    hw_unlock_saving(false);
}

} // extern "C"
