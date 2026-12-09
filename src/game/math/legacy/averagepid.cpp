#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

// 0x0065C6D0: CDECL0 / bare RET. Preserve the live elapsed value across CRT conversion, signed FILD ticks,
// original publication/exception order and the raw pre-floor ticks slot returned in ECX.
void AdvanceRealTime() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x51\n\t"  // 0x65c6d0: push ecx
        ".byte 0xd9,0x05\n\t"  // 0x65c6d1: fld dword ptr [0x9259bc]
        ".long " NFS_ASM_AT(bss_009259BC, +0x0, 0x009259bc) "\n\t"
        ".byte 0xd8,0x05\n\t"  // 0x65c6d7: fadd dword ptr [0x925960]
        ".long " NFS_ASM_AT(bss_00925960, +0x0, 0x00925960) "\n\t"
        ".byte 0xd9,0x05\n\t"  // 0x65c6dd: fld dword ptr [0x894ed8]
        ".long " NFS_ASM_AT(sharedFloat60, +0x0, 0x00894ed8) "\n\t"
        ".byte 0xd8,0xc9\n\t"  // 0x65c6e3: fmul st(1)
        ".byte 0xe8\n\t"  // 0x65c6e5: call 0x7c4b80
        ".long " NFS_ASM_TRUNCATE_X87 "-(.+4)" "\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x65c6ea: test eax, eax
        ".byte 0x89,0x04,0x24\n\t"  // 0x65c6ec: mov dword ptr [esp], eax
        ".byte 0xdb,0x04,0x24\n\t"  // 0x65c6ef: fild dword ptr [esp]
        ".byte 0xd8,0x0d\n\t"  // 0x65c6f2: fmul dword ptr [0x8970f0]
        ".long " NFS_ASM_AT(sharedFloatOneSixtieth, +0x0, 0x008970f0) "\n\t"
        ".byte 0xd8,0xe9\n\t"  // 0x65c6f8: fsubr st(1)
        ".byte 0xd9,0x1d\n\t"  // 0x65c6fa: fstp dword ptr [0x925960]
        ".long " NFS_ASM_AT(bss_00925960, +0x0, 0x00925960) "\n\t"
        ".byte 0xdd,0xd8\n\t"  // 0x65c700: fstp st(0)
        ".byte 0x75,0x05\n\t"  // 0x65c702: jne 0x65c709
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"  // 0x65c704: mov eax, 1
        ".byte 0xd9,0x05\n\t"  // 0x65c709: fld dword ptr [0x9259bc]
        ".long " NFS_ASM_AT(bss_009259BC, +0x0, 0x009259bc) "\n\t"
        ".byte 0x8b,0x0d\n\t"  // 0x65c70f: mov ecx, dword ptr [0x8f82f4]
        ".long " NFS_ASM_AT(realTimeTicks, +0x0, 0x008f82f4) "\n\t"
        ".byte 0xd8,0x0d\n\t"  // 0x65c715: fmul dword ptr [0x893718]
        ".long " NFS_ASM_AT(sharedFloat4000, +0x0, 0x00893718) "\n\t"
        ".byte 0x03,0xc8\n\t"  // 0x65c71b: add ecx, eax
        ".byte 0x89,0x0d\n\t"  // 0x65c71d: mov dword ptr [0x8f82f4], ecx
        ".long " NFS_ASM_AT(realTimeTicks, +0x0, 0x008f82f4) "\n\t"
        ".byte 0xa3\n\t"  // 0x65c723: mov dword ptr [0x8f82fc], eax
        ".long " NFS_ASM_AT(data_008F82FC, +0x0, 0x008f82fc) "\n\t"
        ".byte 0xd8,0x05\n\t"  // 0x65c728: fadd dword ptr [0x8933d4]
        ".long " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n\t"
        ".byte 0x89,0x0d\n\t"  // 0x65c72e: mov dword ptr [0x8f82f8], ecx
        ".long " NFS_ASM_AT(data_008F82F8, +0x0, 0x008f82f8) "\n\t"
        ".byte 0xe8\n\t"  // 0x65c734: call 0x7c4b80
        ".long " NFS_ASM_TRUNCATE_X87 "-(.+4)" "\n\t"
        ".byte 0x8b,0x0d\n\t"  // 0x65c739: mov ecx, dword ptr [0x925b14]
        ".long " NFS_ASM_AT(publishedWallClockTicks, +0x0, 0x00925b14) "\n\t"
        ".byte 0x03,0xc8\n\t"  // 0x65c73f: add ecx, eax
        ".byte 0xa1\n\t"  // 0x65c741: mov eax, dword ptr [0x925968]
        ".long " NFS_ASM_AT(bss_00925968, +0x0, 0x00925968) "\n\t"
        ".byte 0x40\n\t"  // 0x65c746: inc eax
        ".byte 0x89,0x0d\n\t"  // 0x65c747: mov dword ptr [0x925b14], ecx
        ".long " NFS_ASM_AT(publishedWallClockTicks, +0x0, 0x00925b14) "\n\t"
        ".byte 0xa3\n\t"  // 0x65c74d: mov dword ptr [0x925968], eax
        ".long " NFS_ASM_AT(bss_00925968, +0x0, 0x00925968) "\n\t"
        ".byte 0x59\n\t"  // 0x65c752: pop ecx
        ".byte 0xc3\n\t"  // 0x65c753: ret
        ".att_syntax prefix\n\t"
    );
    __builtin_unreachable();
}

// 0x00654030: CDECL0 / bare RET. Publish integer milliseconds before rereading them with FILD; preserve
// the original global-store and exception order and the live ST0 CRT input.
void ResetWorldTime() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0xe8\n\t"  // 0x654030: call 0x6e8de0
        ".long " NFS_ASM_CODE(7245280) "-(.+4)" "\n\t"
        ".byte 0xd8,0x0d\n\t"  // 0x654035: fmul dword ptr [0x893718]
        ".long " NFS_ASM_AT(sharedFloat4000, +0x0, 0x00893718) "\n\t"
        ".byte 0xd8,0x05\n\t"  // 0x65403b: fadd dword ptr [0x8933d4]
        ".long " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n\t"
        ".byte 0xe8\n\t"  // 0x654041: call 0x7c4b80
        ".long " NFS_ASM_TRUNCATE_X87 "-(.+4)" "\n\t"
        ".byte 0xa3\n\t"  // 0x654046: mov dword ptr [0x925ae8], eax
        ".long " NFS_ASM_AT(publishedWorldClockTicks, +0x0, 0x00925ae8) "\n\t"
        ".byte 0xdb,0x05\n\t"  // 0x65404b: fild dword ptr [0x925ae8]
        ".long " NFS_ASM_AT(publishedWorldClockTicks, +0x0, 0x00925ae8) "\n\t"
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"  // 0x654051: mov eax, 1
        ".byte 0xa3\n\t"  // 0x654056: mov dword ptr [0x8f830c], eax
        ".long " NFS_ASM_AT(data_008F830C, +0x0, 0x008f830c) "\n\t"
        ".byte 0xd8,0x0d\n\t"  // 0x65405b: fmul dword ptr [0x890984]
        ".long " NFS_ASM_AT(sharedQuarterMillisecond, +0x0, 0x00890984) "\n\t"
        ".byte 0xa3\n\t"  // 0x654061: mov dword ptr [0x8f8310], eax
        ".long " NFS_ASM_AT(data_008F8310, +0x0, 0x008f8310) "\n\t"
        ".byte 0x33,0xc0\n\t"  // 0x654066: xor eax, eax
        ".byte 0xd9,0x1d\n\t"  // 0x654068: fstp dword ptr [0x8f8308]
        ".long " NFS_ASM_AT(data_008F8308, +0x0, 0x008f8308) "\n\t"
        ".byte 0xa3\n\t"  // 0x65406e: mov dword ptr [0x92596c], eax
        ".long " NFS_ASM_AT(bss_0092596C, +0x0, 0x0092596c) "\n\t"
        ".byte 0xa3\n\t"  // 0x654073: mov dword ptr [0x925970], eax
        ".long " NFS_ASM_AT(bss_00925970, +0x0, 0x00925970) "\n\t"
        ".byte 0xa3\n\t"  // 0x654078: mov dword ptr [0x925974], eax
        ".long " NFS_ASM_AT(bss_00925974, +0x0, 0x00925974) "\n\t"
        ".byte 0xa3\n\t"  // 0x65407d: mov dword ptr [0x8f8314], eax
        ".long " NFS_ASM_AT(data_008F8314, +0x0, 0x008f8314) "\n\t"
        ".byte 0xc3\n\t"  // 0x654082: ret
        ".att_syntax prefix\n\t"
    );
    __builtin_unreachable();
}

}  // namespace nfs::math

// ======================================================== hooks ====

NFS_BIND_CODE(0x0065c6d0, nfs::math::AdvanceRealTime);
NFS_DIAGNOSTIC_CODE(0x0065c6d0, nfs::math::AdvanceRealTime);
NFS_BIND_CODE(0x00654030, nfs::math::ResetWorldTime);
NFS_DIAGNOSTIC_CODE(0x00654030, nfs::math::ResetWorldTime);
