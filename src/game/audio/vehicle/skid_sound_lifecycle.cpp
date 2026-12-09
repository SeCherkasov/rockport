#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/skid_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { SkidSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    // Native 8CF864 has independent actions, not a predecessor chain.
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(state.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(state.sound);
}
__attribute__((naked, noipa)) void DropAsset(SkidSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}
SkidSound* SkidSound::Construct() {
    auto* const fields = static_cast<volatile SkidSound*>(this);
    fields->voiceToken = 0;
    fields->settings = nullptr;
    fields->source = nullptr;
    fields->outputs = nullptr;
    fields->levels = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->selectionIndex = 0;
    fields->table = ::nfs::audio::kSkidSoundDispatch.Address();
    fields->record = nullptr;
    fields->unk_30 = 0;
    fields->unk_34 = 0;
    return this;
}
SkidSound* SkidSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFAE0));
    auto* const sound = static_cast<SkidSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x48, label, allocationEnd));
    if (sound == nullptr) return nullptr;
    auto* const fields = static_cast<volatile SkidSound*>(sound);
    // This inlined native initializer has a different order from Construct.
    fields->enabled = 0;
    fields->unk_04 = 0;
    fields->levels = nullptr;
    fields->outputs = nullptr;
    fields->source = nullptr;
    fields->settings = nullptr;
    fields->voiceToken = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    fields->selectionIndex = 0;
    fields->table = ::nfs::audio::kSkidSoundDispatch.Address();
    fields->record = nullptr;
    fields->unk_30 = 0;
    fields->unk_34 = 0;
    return sound;
}
void SkidSound::ReleaseRecord(SkidRecord* held) {
    void* const inner = static_cast<volatile SkidRecord*>(held)->inner;
    if (inner != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(inner);
    CodeAt<void(void*)>(0x00831682u)(held);
}
void SkidSound::Reset() {
    auto* const fields = static_cast<volatile SkidSound*>(this);
    SkidRecord* const held = fields->record;
    if (held != nullptr) ReleaseRecord(held);
    fields->record = nullptr;
}
void SkidSound::Stop() {
    auto* const fields = static_cast<volatile SkidSound*>(this);
    SkidRecord* const held = fields->record;
    if (held != nullptr) {
        ReleaseRecord(held);
        fields->record = nullptr;
    }
    fields->enabled = 0;
}
void SkidSound::Destroy() {
    Lifetime state{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile SkidSound*>(state.sound);
        fields->table = ::nfs::audio::kSkidSoundDispatch.Address();
        SkidRecord* const held = fields->record;
        state.stage = 0;
        if (held != nullptr) {
            ReleaseRecord(held);
            fields->record = nullptr;
        }
        fields->enabled = 0;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(state.sound, &state.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        state.stage = -1;
    }, ReleaseLifetime, &state);
}
SkidSound* SkidSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
}  // namespace nfs::audio
