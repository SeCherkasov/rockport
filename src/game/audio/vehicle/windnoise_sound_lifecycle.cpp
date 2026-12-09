#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/windnoise_sound.h"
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
struct Lifetime { WindNoiseSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    // Both states have predecessor -1; state 1 does not run state 0.
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
// Native 4F594A: pending self precedes the independent stage-1 store.
__attribute__((naked, noinline)) void DropAsset(WindNoiseSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
void ReleaseDriver(void* driver) {
    void* const inner = Field<void*>(driver);
    if (inner != nullptr) CodeAt<void NFS_THISCALL(void*)>(0x00831782u)(inner);
    CodeAt<void(void*)>(0x00831682u)(driver);
}
}
WindNoiseSound* WindNoiseSound::Construct() {
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    fields->voiceToken = 0;
    fields->source = nullptr;
    fields->packedParameters = nullptr;
    fields->levels = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = ::nfs::audio::kWindNoiseDispatch.Address();
    fields->requested = 0;
    fields->driver = nullptr;
    fields->compatibleSource = nullptr;
    // Native initializes these as raw DWORD stores, not floating conversions.
    Field<unsigned>(this, 0x90) = 0;
    Field<unsigned>(this, 0x94) = 0;
    Field<unsigned>(this, 0x98) = 0;
    Field<unsigned>(this, 0xa0) = 0;
    Field<unsigned>(this, 0xa4) = 0;
    Field<unsigned>(this, 0xa8) = 0;
    return this;
}
void WindNoiseSound::Stop() {
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    void* const held = fields->driver;
    if (held != nullptr) {
        ReleaseDriver(held);
        fields->driver = nullptr;
    }
}
void WindNoiseSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile WindNoiseSound*>(context.sound);
        fields->table = ::nfs::audio::kWindNoiseDispatch.Address();
        void* const driver = fields->driver;
        context.stage = 0;  // Armed even for a null driver.
        if (driver != nullptr) {
            ReleaseDriver(driver);
            fields->driver = nullptr;
        }
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
WindNoiseSound* WindNoiseSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFAC0));
    auto* const sound = static_cast<WindNoiseSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x120, label, allocationEnd));
    return sound != nullptr ? sound->Construct() : nullptr;
}
WindNoiseSound* WindNoiseSound::Delete(const volatile WindNoiseWord& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
void WindNoiseSound::BindPlayer(void* player) {
    using GetRecord = void* NFS_THISCALL(void*);
    auto* const table = Field<GetRecord**>(player);
    void* const record = table[1](player);
    const unsigned playerKind = (Field<unsigned>(record) >> 4) & 0xfff;
    if (playerKind == 0xd) static_cast<volatile WindNoiseSound*>(this)->firstPlayer = player;
    else if (playerKind == 0xe) static_cast<volatile WindNoiseSound*>(this)->secondPlayer = player;
}
void WindNoiseSound::AttachSource(void* incoming) {
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    const unsigned incomingKind = Field<unsigned>(incoming, 0x14);
    fields->compatibleSource = incomingKind == 2 || incomingKind == 3 || incomingKind == 4 ||
        incomingKind == 12 || incomingKind == 5 ? incoming : nullptr;
    fields->source = incoming;
    fields->firstDirection = 0;
    fields->secondDirection = 1;
}
}  // namespace nfs::audio
