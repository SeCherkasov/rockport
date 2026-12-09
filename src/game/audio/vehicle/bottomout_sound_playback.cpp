#if defined(__x86_64__)
#include "game/audio/vehicle/bottomout_sound.h"
namespace nfs::audio { void BottomOutSound::Land(const volatile float& strength, unsigned char marker) { LandBottomOutSound(*this, strength, marker); } void BottomOutSound::Start(unsigned level) { StartBottomOutSound(*this, level); } void BottomOutSound::Publish() { PublishBottomOutSound(*this); } }
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/vehicle/bottomout_sound.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL cStichWrapper_cStichWrapper(void*, void*);
unsigned char g_EAXIsPaused();
namespace {
// The four strength bands selected at 0x004F02B9 use Q15 gain.
constexpr unsigned kTransientGainByStrength[] = {0x32c8u, 0x3a98u, 0x5dc0u, 0x7fffu};

template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
float ReadFloat(const volatile BottomOutWord& cell) { return __builtin_bit_cast(float, static_cast<unsigned>(cell)); }
int Remainder(int counter) { return counter % 4; }
using GetStitch = unsigned NFS_THISCALL(void*, unsigned, unsigned);
// Start 4DE526 writes S+4 but compares the still-wide unsigned conversion.
__attribute__((naked, noinline)) long double RoundLevel(volatile BottomOutWord*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%eax\n\tfildl (%%edx)\n\ttestl %%eax, %%eax\n\tjge 1f\n\t"
        "fadds " NFS_ASM_AT(sharedUnsigned32WrapFloat, +0x0, 0x00891214) "\n\t1: fsts (%%edx)\n\tret" : : : "memory");
}
// Start 4DE58E: both GetStitch words are outgoing before the counter store.
__attribute__((naked, noinline)) void* FetchStart(void*, unsigned, volatile int*, int) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 24(%%esp), %%ecx\n\tmovl %%ecx, (%%edx)\n\tmovl %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(4958048) "\n\t.cfi_adjust_cfa_offset -8\n\tret" : : : "memory");
}
// Land/Start: three outgoing zeros precede credit removal and publication.
__attribute__((naked, noinline)) void PublishAndPlay(void*, volatile int*, void* volatile*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\tmovl 12(%%esp), %%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $-1, (%%edx)\n\tmovl %%eax, (%%ecx)\n\t"
        "movl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(5045472) "\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : : "memory");
}
struct Creation {
    void* stitch;
    volatile BottomOutWord* allocationCell;
    void* volatile* destination;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004b0cd0u)(reinterpret_cast<void*>(*context.allocationCell));
}
void CreateVoice(void* stitch, volatile BottomOutWord& allocationCell, void* volatile& destination) {
    Creation context{stitch, &allocationCell, &destination};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        void* const raw = CodeAt<void*(unsigned)>(0x004b0cc0u)(0x6c);
        // Land S+8 / Start S+4 are the native raw-allocation cleanup cells.
        *context.allocationCell = reinterpret_cast<unsigned>(raw);
        context.stage = 0;
        void* const voice = raw != nullptr ? cStichWrapper_cStichWrapper(raw, context.stitch) : nullptr;
        PublishAndPlay(voice, &context.stage, context.destination);
    }, ReleaseCreation, &context);
}
void Defaults(volatile unsigned* packet) {
    packet[1] = 0x7fff;
    packet[2] = 0x1000;
    packet[0] = 0;
    packet[3] = 0;
    packet[4] = 0;
    packet[5] = 0;
}
unsigned Spatial(void* packed, bool high) {
    if (packed == nullptr) return 0;
    void* const world = Global<void*>(NFS_AT(bss_00911FA8));
    void* const record = Field<void*>(world, 0x24);
    const bool allowed = Field<unsigned>(record, 0x24) != 0;
    const unsigned value = Field<unsigned>(packed);
    return allowed ? ((high ? value >> 16 : value) & 0xffff) : 0;
}
// Standing channels retain their receiver across preparation of the six words.
__attribute__((naked, noinline)) void PublishHeld(void*, volatile unsigned*, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%edx, 4(%%eax)\n\tmovl $0x1000, 8(%%eax)\n\t"
        "call " NFS_ASM_CODE(5035376) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// Transients reload the actual slot after pushing the packet, before its stores.
__attribute__((naked, noinline)) void PublishSlot(void* volatile*, volatile unsigned*, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%%ecx), %%ecx\n\t"
        "movl %%edx, 4(%%eax)\n\tmovl $0x1000, 8(%%eax)\n\t"
        "call " NFS_ASM_CODE(5035376) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void DeleteVoice(void* voice) {
    if (voice == nullptr) return;
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = Field<Delete**>(voice);
    table[0](voice, 1);
}
}
void BottomOutSound::Land(const volatile BottomOutWord& strengthCell, volatile BottomOutWord& whichCell) {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    int slot = -1;
    if (fields->transient[0] == nullptr) slot = 0;
    if (fields->transient[1] == nullptr) slot = 1;
    if (fields->transient[2] == nullptr) slot = 2;
    else if (slot == -1) return;
    long double strength;
    const float initialStrength = ReadFloat(strengthCell);
    const float zero = Global<float>(NFS_AT(sharedFloatZero));
    if (initialStrength > zero) {
        strength = ReadFloat(strengthCell);
        const long double ceiling = Global<float>(NFS_AT(sharedSignedByteMaximum));
        if (ceiling < static_cast<long double>(ReadFloat(strengthCell))) strength = ceiling;
    } else strength = Global<float>(NFS_AT(sharedFloatZero));
    const bool second = *reinterpret_cast<const volatile unsigned char*>(&whichCell) != 0;
    volatile int& counter = Global<int>(second ? NFS_AT(bss_00914AE4) : NFS_AT(bss_00914AE0));
    const int remainder = Remainder(counter);
    const float scale = Global<float>(second ? NFS_AT(rdata_008987A4) : NFS_AT(rdata_00898854));
    const unsigned step = static_cast<unsigned>(math::IntegerConversion::ToInt32(strength * scale));
    const unsigned number = static_cast<unsigned>(remainder) - (step << 2) + (second ? 0x5d : 0x51);
    counter = remainder + 1;
    void* const world = Global<void*>(NFS_AT(bss_00911FA8));
    void* const playback = Field<void*>(world, 0x88);
    void* const stitch = reinterpret_cast<void*>(Named<GetStitch>(&GetStitch_4ba760)(playback, 0u, number));
    CreateVoice(stitch, whichCell, fields->transient[slot]);
    // Land 4DE4B0/4DE4B4 converts the fresh actual strength through x87.
    asm volatile("flds %1\n\tfstps %0" : "=m"(fields->strengths[slot])
        : "m"(strengthCell) : "memory", "st");
    void* const levels = fields->levels;
    const float fresh = ReadFloat(strengthCell);
    Field<unsigned>(levels, 4) = 0x7fff;
    const unsigned scaled = static_cast<unsigned>(math::IntegerConversion::ToInt32(static_cast<long double>(fresh))) << 8;
    Field<unsigned>(fields->levels, 0xc) = scaled;
}
void BottomOutSound::Start(volatile BottomOutWord& levelCell) {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    if (fields->single != nullptr) return;
    const long double original = RoundLevel(&levelCell);
    long double strength;
    if (original > Global<float>(NFS_AT(sharedFloatZero))) {
        strength = ReadFloat(levelCell);
        const long double ceiling = Global<float>(NFS_AT(sharedSignedByteMaximum));
        if (ceiling < static_cast<long double>(ReadFloat(levelCell))) strength = ceiling;
    } else strength = Global<float>(NFS_AT(sharedFloatZero));
    volatile int& counter = Global<int>(NFS_AT(bss_00914AE8));
    const int remainder = Remainder(counter);
    const unsigned step = static_cast<unsigned>(math::IntegerConversion::ToInt32(
        strength * Global<float>(NFS_AT(rdata_00898854))));
    void* const world = Global<void*>(NFS_AT(bss_00911FA8));
    void* const playback = Field<void*>(world, 0x88);
    const unsigned number = static_cast<unsigned>(remainder) - (step << 2) + 0x51;
    void* const stitch = FetchStart(playback, number, &counter, remainder + 1);
    CreateVoice(stitch, levelCell, fields->single);
    Field<unsigned>(fields->levels, 8) = 0x7fff;
}
void BottomOutSound::Publish() {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    Field<unsigned>(fields->levels, 8) = 0;
    Field<unsigned>(fields->levels, 4) = 0;
    volatile unsigned packet[6];
    void* const first = fields->single;
    if (first != nullptr) {
        void* const packed = fields->packedParameters;
        Defaults(packet);
        packet[3] = Spatial(packed, true);
        const unsigned volume = packed != nullptr ? (Field<unsigned>(packed) >> 16) & 0x7fff : 0;
        PublishHeld(first, packet, volume);
        void* const living = fields->single;
        if (Field<unsigned char>(living, 0x20) == 0) {
            DeleteVoice(living);
            fields->single = nullptr;
        }
    }
    void* const second = fields->auxiliary;
    if (second != nullptr) {
        void* const packed = fields->packedParameters;
        Defaults(packet);
        packet[3] = Spatial(packed, false);
        const unsigned volume = packed != nullptr ? (Field<unsigned>(packed, 4) >> 16) & 0x7fff : 0;
        PublishHeld(second, packet, volume);
        void* const living = fields->auxiliary;
        if (Field<unsigned char>(living, 0x20) == 0) {
            DeleteVoice(living);
            fields->auxiliary = nullptr;
        }
    }
    for (unsigned index = 0; index != 3; ++index) {
        if (fields->transient[index] == nullptr) continue;
        void* const packed = fields->packedParameters;
        Defaults(packet);
        packet[3] = Spatial(packed, false);
        const unsigned reading = packed != nullptr ? (Field<unsigned>(packed) >> 16) & 0x7fff : 0;
        int step = math::IntegerConversion::ToInt32(static_cast<long double>(fields->strengths[index])) >> 5;
        if (step <= 0) step = 0;
        else if (step > 3) step = 3;
        const unsigned scale = kTransientGainByStrength[step];
        const unsigned volume = static_cast<unsigned>(static_cast<int>(scale * reading) >> 15);
        PublishSlot(&fields->transient[index], packet, volume);
        if (Field<unsigned char>(fields->transient[index], 0x20) == 0 || g_EAXIsPaused() != 0) {
            DeleteVoice(fields->transient[index]);
            fields->transient[index] = nullptr;
        }
    }
}
}  // namespace nfs::audio

#endif
