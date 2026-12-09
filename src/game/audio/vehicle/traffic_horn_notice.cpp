#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/session/session_race_settings.h"
#include "game/audio/vehicle/carsfx_traffichorn.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double SineOfRadians(float); }
namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
float FromBits(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, 4);
    return value;
}
// 4E7019..7088: horizontal deltas round separately, vertical stays wide.
// FST32 reach is a copy; the first comparison still consumes the wide root.
__attribute__((naked, noinline)) unsigned MeasureReach(TrafficHornSound*, int, float*, float*) {
    asm volatile(
        "pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\tsubl $12, %%esp\n\t"
        "movl 28(%%esp), %%esi\n\tmovl 32(%%esp), %%eax\n\t"
        "movl 36(%%esp), %%edi\n\tmovl 40(%%esp), %%ebx\n\t"
        "movl " NFS_ASM_AT(bss_009142D0, +0x0, 0x009142d0) "(,%%eax,4), %%ecx\n\tmovl 0x34(%%ecx), %%eax\n\t"
        "flds 0x40(%%eax)\n\tmovl 0x48(%%eax), %%edx\n\tflds 0x44(%%eax)\n\t"
        "movl 0x14(%%esi), %%eax\n\tmovl %%edx, (%%esp)\n\tmovl 0x34(%%eax), %%eax\n\t"
        "flds 0x40(%%eax)\n\tmovl 0x44(%%eax), %%ecx\n\tmovl 0x48(%%eax), %%edx\n\t"
        "fxch %%st(2)\n\tfsub %%st(2), %%st\n\tmovl %%ecx, 4(%%esp)\n\t"
        "movl %%edx, 8(%%esp)\n\tfstps (%%edi)\n\tfstp %%st(1)\n\t"
        "fsubs 4(%%esp)\n\tfstps 4(%%edi)\n\tflds (%%esp)\n\tfsubs 8(%%esp)\n\t"
        "flds 4(%%edi)\n\tfmuls 4(%%edi)\n\tflds (%%edi)\n\tfmuls (%%edi)\n\t"
        "faddp\n\tfld %%st(1)\n\tfmul %%st(2), %%st\n\tfaddp\n\tfsqrt\n\t"
        "fstp %%st(1)\n\tfsts (%%ebx)\n\tfcomps " NFS_ASM_AT(rdata_00897DFC, +0x0, 0x00897dfc) "\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tsetz %%al\n\tmovzbl %%al, %%eax\n\t"
        "addl $12, %%esp\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tret"
        : : : "memory");
}
// 4E70A3..713D is one pending packet window: the first normalize pair stays
// on the stack through the second call, output copies and early dot products.
// Both calls use the same output buffer. The four words are removed only
// after reading the mode byte and adding the first two products.
__attribute__((naked, noinline)) unsigned NormalizeAndDot(
    TrafficHornSound*, float*, float*, float*, float*) {
    asm volatile(
        "pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\tpushl %%ebp\n\t"
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%edi\n\t"
        "movl 28(%%esp), %%ebx\n\tmovl 32(%%esp), %%ebp\n\t"
        "pushl %%edi\n\tpushl %%ebx\n\tmovl $0, 8(%%edi)\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "movl (%%ebx), %%edx\n\tmovl 4(%%ebx), %%eax\n\tmovl 8(%%ebx), %%ecx\n\t"
        "movl %%edx, (%%edi)\n\tmovl 0x14(%%esi), %%edx\n\t"
        "movl %%eax, 4(%%edi)\n\tmovl %%ecx, 8(%%edi)\n\tmovl 0x34(%%edx), %%eax\n\t"
        "flds 0x14(%%eax)\n\tmovl 0x10(%%eax), %%eax\n\tfstps 4(%%ebp)\n\t"
        "pushl %%ebp\n\tpushl %%ebx\n\tmovl %%eax, (%%ebp)\n\tmovl $0, 8(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "flds 4(%%ebx)\n\tfmuls 4(%%edi)\n\tmovl (%%ebx), %%eax\n\t"
        "flds (%%ebx)\n\tmovl 4(%%ebx), %%ecx\n\tfmuls (%%edi)\n\t"
        "movl 8(%%ebx), %%edx\n\tmovl %%eax, (%%ebp)\n\t"
        "movb " NFS_ASM_AT(nfs_session_race_settings, +0x0, 0x00904fb8) "+0x40, %%al\n\tfaddp\n\taddl $16, %%esp\n\t"
        "testb %%al, %%al\n\tmovl 36(%%esp), %%esi\n\t"
        "flds 8(%%ebx)\n\tfmuls 8(%%edi)\n\tmovl %%ecx, 4(%%ebp)\n\t"
        "movl %%edx, 8(%%ebp)\n\tfaddp\n\tfstps (%%esi)\n\t"
        "popl %%ebp\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tret"
        : : : "memory");
}

}
unsigned char TrafficHornSound::Notices(int index) {
    float flat[3];
    float reach;
    if (MeasureReach(this, index, flat, &reach) != 0) return 0;
    if (reach < *reinterpret_cast<volatile float*>(NFS_AT(sharedFloat3))) return 1;
    float unit[3];
    float facing[3];
    float along;
    const unsigned char mode = static_cast<unsigned char>(
        NormalizeAndDot(this, flat, unit, facing, &along));
    if (mode != 0 || *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B0898)) != 0) {
        const long double cone = math::SineOfRadians(FromBits(0x4064fcb9));
        return cone > static_cast<long double>(along) ? 0 : 1;
    }
    const long double ahead = math::SineOfRadians(FromBits(0x4011361e));
    if (ahead < static_cast<long double>(along)) return 1;
    const long double behind = math::SineOfRadians(FromBits(0x4011361e));
    if (-behind > static_cast<long double>(along) &&
        reach < *reinterpret_cast<volatile float*>(NFS_AT(earlySharedFloatTen))) return 1;
    return 0;
}
}  // namespace nfs::audio
