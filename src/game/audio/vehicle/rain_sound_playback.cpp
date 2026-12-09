#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_rain.h"
namespace nfs::audio {
void RainSound::Play() { PlayRainSound(*this); }
void RainSound::Stop() { StopRainSound(*this); }
void RainSound::ReleaseVoice() { ReleaseRainVoice(*this); }
void RainSound::RearmVoice() { RearmRainVoice(*this); }
void RainSound::PublishLevels() { PublishRainSoundLevels(*this); }
}
#else
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/carsfx_rain.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
using VoiceCall = void NFS_THISCALL(void*);
struct Creation {
    RainSound* sound;
    void* volatile raw = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d7bc0u)(context.raw);
}
// 4DCEB6..CEE7: Build's three words precede the ten parameter stores.
__attribute__((naked, noinline)) int BuildRain(void*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tleal 4(%%eax), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_009147E4, +0x0, 0x009147e4) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0, (%%edx)\n\tmovl $0, 8(%%eax)\n\t"
        "movl $0, 12(%%eax)\n\tmovl $0, 16(%%eax)\n\t"
        "movl $0, 20(%%eax)\n\tmovl $0, 24(%%eax)\n\t"
        "movl $0x61a8, 28(%%eax)\n\tmovl $0, 32(%%eax)\n\t"
        "movl $0x7fff, 36(%%eax)\n\tmovl $0, 40(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret" : : : "memory");
}
}
void RainSound::Play() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    if (fields->voice != nullptr) {
        auto* const table = Field<VoiceCall**>(this);
        table[8](this);
        fields->stopping = 0;
        return;
    }
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    CodeAt<void NFS_THISCALL(void*, void*)>(0x004b8db0u)(world, this);
    Creation context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        void* const raw = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x2c);
        context.raw = raw;
        context.stage = 0;
        if (raw != nullptr && BuildRain(raw) < 0) {
            void* const type = reinterpret_cast<void*>(NFS_AT(bss_009147E4));
            CodeAt<void NFS_THISCALL(void*, void*)>(0x0083198bu)(
                type, reinterpret_cast<void*>(NFS_AT(data_008F0318)));
            CodeAt<int(void*, void*, void*)>(0x00831a8au)(
                type, static_cast<unsigned char*>(raw) + 4, raw);
        }
        auto* const fields = static_cast<volatile RainSound*>(context.sound);
        fields->voice = raw;
        fields->stopping = 0;
        context.stage = -1;
    }, ReleaseCreation, &context);
}
void RainSound::Stop() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    void* const initial = fields->voice;
    if (initial == nullptr) return;
    fields->fade = 10.0f;
    fields->stopping = 1;
    Field<unsigned>(initial, 0x18) = 1;
    void* const voice = fields->voice;
    void* const listener = Field<void*>(voice);
    if (listener != nullptr) CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(
        listener, static_cast<unsigned char*>(voice) + 4);
}
void RainSound::RearmVoice() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    void* const initial = fields->voice;
    if (initial == nullptr) return;
    void* const guard = Field<void*>(initial);
    int scratch = 0;
    if (guard != nullptr) MessageBankNodeLists::ReadReferenceCount(guard, &scratch);
    void* const source = fields->source;
    bool high = false;
    if (Field<int>(source, 0xc8) != 0) {
        if (Field<int>(source, 0xc4) == 1) high = true;
        else if (Field<int>(source, 0xc8) != 0 && Field<int>(source, 0xc4) == 0) high = true;
    }
    void* const packed = fields->packedParameters;
    int strength = packed == nullptr ? 0 : static_cast<int>(high ?
        (Field<unsigned>(packed) >> 16) & 0x7fffu : Field<unsigned>(packed) & 0x7fffu);
    void* const strengthVoice = fields->voice;
    strength = strength < 0 ? 0 : strength > 0x7fff ? 0x7fff : strength;
    Field<int>(strengthVoice, 0xc) = strength;
    Field<int>(fields->voice, 0x14) = 0;
    void* const modeVoice = fields->voice;
    int mode = high ? 1 : 0;
    mode = mode < 0 ? 0 : mode > 3 ? 3 : mode;
    Field<int>(modeVoice, 4) = mode;
    Field<int>(fields->voice, 8) = 0;
    Field<int>(fields->voice, 0x10) = 0x1b58;
    void* const voice = fields->voice;
    void* const listener = Field<void*>(voice);
    if (listener != nullptr) CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(
        listener, static_cast<unsigned char*>(voice) + 4);
}
void RainSound::PublishLevels() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    const int level = fields->voice != nullptr && fields->stopping == 0 ? 0x7fff : 0;
    Field<int>(fields->levels, 8) = level;
}
}  // namespace nfs::audio

#endif
