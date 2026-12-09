#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/carsfx_rain.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { RainSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void*);
void ReleaseCredit(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
void ReleaseLifetime(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseLifetime, payload);
}
void ReleaseCsis(void* held) {
    void* const listener = *static_cast<void* volatile*>(held);
    if (listener != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(listener);
    CodeAt<void(void*)>(0x00831682u)(held);
}
// 4F61D8..61E6: pending self precedes the root-only credit.
__attribute__((naked, noinline)) void DropAsset(RainSound*, volatile int*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}
RainSound* RainSound::Initialize() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    fields->unk_1c = 0;
    fields->source = nullptr;
    fields->car = nullptr;
    fields->levels = nullptr;
    fields->packedParameters = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x68);
    fields->voice = nullptr;
    fields->stopping = 0;
    fields->thunderCount = 0;
    *reinterpret_cast<volatile unsigned*>(&fields->thunderClock) = 0;
    *reinterpret_cast<volatile unsigned*>(&fields->nextThunder) = 0;
    fields->weatherBinding = nullptr;
    return this;
}
RainSound* RainSound::Create(unsigned end) {
    const unsigned selectedEnd = end != 0 ? 1u : 0u;
    const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB80));
    auto* const sound = static_cast<RainSound*>(Alloc(0x50,
        reinterpret_cast<const char*>(label), selectedEnd));
    return sound != nullptr ? sound->Initialize() : nullptr;
}
void RainSound::ReleaseVoice() {
    auto* const fields = static_cast<volatile RainSound*>(this);
    void* const held = fields->voice;
    if (held != nullptr) ReleaseCsis(held);
    fields->voice = nullptr;
    fields->stopping = 0;
}
void RainSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile RainSound*>(context.sound);
        fields->table = NFS_AT(rdata_00899664, 0x68);
        void* const held = fields->voice;
        context.stage = 0;
        if (held != nullptr) ReleaseCsis(held);
        fields->voice = nullptr;
        fields->stopping = 0;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
RainSound* RainSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
}  // namespace nfs::audio
