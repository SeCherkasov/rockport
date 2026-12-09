#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/helicopter_effect_sound.h"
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
struct Lifetime { HelicopterEffectSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    // Native 8CFBF0 has two independent predecessors -1.
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
// Native 4F7184 keeps self outgoing while arming the second EH credit.
__attribute__((naked, noinline)) void DropAsset(HelicopterEffectSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
void ReleaseVoice(void* voice) {
    void* const inner = Field<void*>(voice);
    if (inner != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(inner);
    CodeAt<void(void*)>(0x00831682u)(voice);
}
}

HelicopterEffectSound* HelicopterEffectSound::Construct() {
    auto* const fields = static_cast<volatile HelicopterEffectSound*>(this);
    fields->voiceToken = 0;
    fields->compatibleSource = nullptr;
    fields->source = nullptr;
    fields->packedParameters = nullptr;
    fields->levels = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x358);
    fields->voice = nullptr;
    fields->unk_38 = 0;
    fields->distance = 0;
    fields->unk_4C = 0;
    fields->unk_50 = 0;
    fields->unk_28 = 0;
    fields->unk_44 = 16000;  // Native stores an integer, not float bits.
    fields->unk_48 = 0;
    fields->unk_2C = 0;
    fields->speed = 0;
    fields->unk_30 = 0;
    fields->unk_34 = 0;
    fields->rotation = 0;
    fields->helicopter = nullptr;
    return this;
}
void HelicopterEffectSound::Stop() {
    auto* const fields = static_cast<volatile HelicopterEffectSound*>(this);
    void* const held = fields->voice;
    if (held != nullptr) ReleaseVoice(held);
    fields->voice = nullptr;
}
void HelicopterEffectSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile HelicopterEffectSound*>(context.sound);
        fields->table = NFS_AT(rdata_00899664, 0x358);
        void* const held = fields->voice;
        context.stage = 0;
        if (held != nullptr) ReleaseVoice(held);
        fields->voice = nullptr;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
HelicopterEffectSound* HelicopterEffectSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFD6C));
    auto* const sound = static_cast<HelicopterEffectSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x60, label, allocationEnd));
    return sound != nullptr ? sound->Construct() : nullptr;
}
HelicopterEffectSound* HelicopterEffectSound::Delete(const volatile HelicopterEffectWord& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
void HelicopterEffectSound::BindHelicopter(void* player) {
    using GetRecord = void* NFS_THISCALL(void*);
    GetRecord* const callback = Field<GetRecord**>(player)[1];
    void* const record = callback(player);
    if ((Field<unsigned>(record) & 0xfff0u) == 0)
        static_cast<volatile HelicopterEffectSound*>(this)->helicopter = player;
}
}  // namespace nfs::audio
