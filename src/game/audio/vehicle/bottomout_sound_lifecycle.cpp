#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/bottomout_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
void DeleteVoice(void* voice) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = Field<Delete**>(voice);
    table[0](voice, 1);
}
struct Lifetime { BottomOutSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
// 4F6A71: pending self exists before the independent stage-1 credit.
__attribute__((naked, noinline)) void DropAsset(BottomOutSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}
BottomOutSound* BottomOutSound::Construct() {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    fields->voiceToken = 0;
    fields->source = nullptr;
    fields->vehicle = nullptr;
    fields->levels = nullptr;
    fields->packedParameters = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x288);
    fields->single = nullptr;
    fields->transient[0] = nullptr;
    fields->strengths[0] = 0.0f;
    fields->transient[1] = nullptr;
    fields->strengths[1] = 0.0f;
    fields->transient[2] = nullptr;
    fields->strengths[2] = 0.0f;
    fields->auxiliary = nullptr;
    fields->flagAB = 1;
    fields->flagCD = 1;
    fields->timerCD = 0.0f;
    fields->timerAB = 0.0f;
    fields->latch = 0;
    return this;
}
void* BottomOutSound::Acquire() {
    void* const packed = static_cast<volatile BottomOutSound*>(this)->packedParameters;
    if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
    return packed;
}
void BottomOutSound::Release() {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    for (unsigned index = 0; index != 3; ++index) {
        void* const voice = fields->transient[index];
        if (voice != nullptr) DeleteVoice(voice);
        fields->transient[index] = nullptr;
    }
    void* const voice = fields->single;
    if (voice != nullptr) DeleteVoice(voice);
    void* const extra = fields->auxiliary;
    fields->single = nullptr;
    if (extra != nullptr) DeleteVoice(extra);
    fields->auxiliary = nullptr;
}
void BottomOutSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile BottomOutSound*>(context.sound);
        fields->table = NFS_AT(rdata_00899664, 0x288);
        context.stage = 0;
        context.sound->Release();
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
BottomOutSound* BottomOutSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFC74));
    auto* const sound = static_cast<BottomOutSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x6c, label, allocationEnd));
    return sound != nullptr ? sound->Construct() : nullptr;
}
BottomOutSound* BottomOutSound::Delete(const volatile BottomOutWord& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
}  // namespace nfs::audio
