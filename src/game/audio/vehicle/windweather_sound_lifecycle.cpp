#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/windweather_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
struct Lifetime { WindWeatherSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    // Native 8CF838 has two independent actions, each with predecessor -1.
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
// 4F5A14..5A22 keeps self outgoing while the independent second stage is armed.
__attribute__((naked, noipa)) void DropAsset(WindWeatherSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}

WindWeatherSound* WindWeatherSound::Construct() {
    auto* const fields = static_cast<volatile WindWeatherSound*>(this);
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
    fields->table = ::nfs::audio::kWindWeatherDispatch.Address();
    fields->voiceId = 0;
    fields->record = nullptr;
    return this;
}
WindWeatherSound* WindWeatherSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFAD0));
    auto* const sound = static_cast<WindWeatherSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x38, label, allocationEnd));
    if (sound == nullptr) return nullptr;
    auto* const fields = static_cast<volatile WindWeatherSound*>(sound);
    // The inlined native factory has its own order, distinct from Construct.
    fields->enabled = 0;
    fields->unk_04 = 0;
    fields->levels = nullptr;
    fields->packedParameters = nullptr;
    fields->source = nullptr;
    fields->compatibleSource = nullptr;
    fields->voiceToken = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    fields->kind = 0;
    fields->table = ::nfs::audio::kWindWeatherDispatch.Address();
    fields->voiceId = 0;
    fields->record = nullptr;
    return sound;
}
void WindWeatherSound::ReleaseRecord(WindWeatherRecord* record) {
    void* const inner = static_cast<volatile WindWeatherRecord*>(record)->inner;
    if (inner != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(inner);
    CodeAt<void(void*)>(0x00831682u)(record);
}
void WindWeatherSound::Stop() {
    auto* const fields = static_cast<volatile WindWeatherSound*>(this);
    WindWeatherRecord* const held = fields->record;
    if (held != nullptr) ReleaseRecord(held);
    fields->record = nullptr;
}
void WindWeatherSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile WindWeatherSound*>(context.sound);
        fields->table = ::nfs::audio::kWindWeatherDispatch.Address();
        WindWeatherRecord* const held = fields->record;
        context.stage = 0;  // Native arms this stage even for null.
        if (held != nullptr) ReleaseRecord(held);
        fields->record = nullptr;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
WindWeatherSound* WindWeatherSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
void* WindWeatherSound::Start() {
    void* const packed = static_cast<volatile WindWeatherSound*>(this)->levels;
    if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
    return packed;
}
}  // namespace nfs::audio
