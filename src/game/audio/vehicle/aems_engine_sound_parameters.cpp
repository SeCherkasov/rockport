#if defined(__x86_64__)
#include "game/audio/vehicle/aems_engine_sound.h"
namespace nfs::audio { unsigned AemsEngineSound::PublishParameters() { return PublishAemsEngineParameters(*this); } }
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/vehicle/aems_engine_sound_detail.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/integer_conversion_x87.h"

namespace nfs::audio {
int PitchMultiplier_4ea620(unsigned);
int NFS_THISCALL Guarded_83179c(void*, void*);
using namespace aemsenginedetail;

// Native reads the node after the callback but before publishing the rounded
// blend. Keep that held pointer and the exact F32 scratch store together.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AemsEngineSound::CaptureBlend(volatile float& blend) {
    AemsEngineSound* const self = this;
    void* node;
    volatile float* const destination = &blend;
    asm volatile(
        "mov %[self],%%esi\n\tmov 0x38(%%esi),%%ecx\n\t"
        "mov 0x18(%%esi),%%eax\n\tmov (%%ecx),%%edx\n\t"
        "mov 0xd8(%%eax),%%edi\n\tcall *0x44(%%edx)\n\t"
        "fsubs %[origin]\n\tmov 0x28(%%esi),%%ebx\n\t"
        "fmuls %[normalise]\n\tflds 0x9c(%%edi)\n\t"
        "fsubs 0x98(%%edi)\n\tfmulp %%st,%%st(1)\n\t"
        "fadds 0x98(%%edi)\n\tmov %[destination],%%eax\n\t"
        "fstps (%%eax)\n\tmov %%ebx,%%eax"
        : "=a"(node)
        : [self] "m"(self), [destination] "m"(destination),
          [origin] "m"(Global<const volatile float>(NFS_AT(sharedMillisecondsPerSecond))),
          [normalise] "m"(Global<const volatile float>(NFS_AT(rdata_008970C8)))
        : "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return node;
}

// FST, not FSTP: scaled cents remain ST1 through the original accepted CRT
// conversion, and are removed only after its EDX:EAX answer. No F32 reload.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int AemsEngineSound::ShapePitch(int base, int cents) {
    AemsEngineSound* const self = this;
    int result;
    asm volatile(
        "fildl %[cents]\n\tmov %[self],%%ecx\n\t"
        "fmuls %[scale]\n\tfsts 0x3c(%%ecx)\n\t"
        "fildl %[base]\n\tfmul %%st(1),%%st\n\tfsubs %[offset]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\tfstp %%st(0)"
        : "=a"(result)
        : [self] "m"(self), [cents] "m"(cents), [base] "m"(base),
          [scale] "m"(Global<const volatile float>(NFS_AT(rdata_00897670))),
          [offset] "m"(Global<const volatile float>(NFS_AT(rdata_00899150)))
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
namespace {
int HighHalf(void* packed, unsigned field) {
    return packed == nullptr ? 0 : (At<unsigned>(packed, field) >> 16) & 0x7fff;
}
int GatedLevel(AemsEngineSound* self) {
    void* const packed = At<void*>(self, 0x10);
    if (packed == nullptr) return 0;
    void* const world = Global<void* volatile>(NFS_AT(bss_00911FA8));
    void* const owner = At<void*>(world, 0x24);
    const int enabled = At<int>(owner, 0x24);
    const unsigned word = At<unsigned>(packed);
    return enabled == 0 ? 0 : word & 0xffffu;
}
}
unsigned AemsEngineSound::PublishParameters() {
    volatile float blend;
    if (CaptureBlend(blend) == nullptr) return 0;
    const int base = Add(At<int>(this, 0x40), 16000);
    void* const packed = At<void*>(this, 0x10);
    const int cents = packed == nullptr ? 0 :
        PitchMultiplier_4ea620(At<unsigned>(packed, 8) & 0xffffu);
    const int pitch = ShapePitch(base, cents);
    const int scale = HighHalf(packed, 0);
    At<int>(At<void*>(this, 0xc), 4) = scale;
    const int sourceLevel = At<int>(At<void*>(this, 0x38), 0xd0);
    // Native captures this first destination before the fixed-point arithmetic.
    void* const firstNode = At<void*>(this, 0x28);
    const int shaped = Subtract(
        MultiplyShift15(MultiplyShift15(sourceLevel, scale), 0x7fff), 0x7fff);
    At<int>(firstNode, 0x14) = Clamp(shaped, -0x7fff, 0);
    At<int>(At<void*>(this, 0x28), 0x18) = Clamp(shaped, -0x7fff, 0);
    const int decay = math::IntegerConversion::ToInt32(blend);
    At<int>(At<void*>(this, 0x28), 8) = Clamp(decay, 0, 0x2710);
    At<int>(At<void*>(this, 0x28), 0x44) = Clamp(pitch, -0x3fff, 0x3fff);

    void* const parameterSource = At<void*>(this, 0x38);
    using Reading = long double NFS_THISCALL(void*);
    auto* const read = reinterpret_cast<Reading*>(
        At<unsigned>(At<void*>(parameterSource), 0x4c));
    const long double answer = read(parameterSource);
    const int level = math::IntegerConversion::ToInt32(
        answer * Constant(NFS_AT(rdata_0089913C)));
    At<int>(At<void*>(this, 0x28), 0x10) = Clamp(level, 0, 0x400);
    const int obstruction = At<int>(At<void*>(this, 0x38), 0x12c);
    At<int>(At<void*>(this, 0x28), 0x48) = Clamp(obstruction, 0, 0x400);
    const int gate = GatedLevel(this);
    At<int>(At<void*>(this, 0x28), 0x40) = Clamp(gate, 0, 0x10000);
    int air = HighHalf(At<void*>(this, 0x10), 8);
    const int ceiling = At<int>(At<void*>(this, 0x38), 0x134);
    if (ceiling < air) air = ceiling;
    const int finalAir = Clamp(air, 0, 0x61a8);
    At<int>(At<void*>(this, 0x28), 0x58) = finalAir;
    void* const node = At<void*>(this, 0x28);
    void* const handle = At<void*>(node);
    if (handle != nullptr) return Guarded_83179c(handle, Field(node, 4));
    return static_cast<unsigned>(finalAir);
}
}
#endif
