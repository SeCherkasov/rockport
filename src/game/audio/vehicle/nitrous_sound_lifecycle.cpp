#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/vehicle/carsfx_nitrous.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime {
    NitrousSound* sound;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    // The native state2 edge goes directly to -1, bypassing line and asset.
    context.stage = stage == 1 ? 0 : -1;
    if (stage == 1)
        InterpolationLine::Destroy(&context.sound->fade);
    else if (stage == 0)
        CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 2)
        CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
struct Allocation {
    volatile unsigned& cell;
    NitrousSound* volatile block = nullptr;
    NitrousSound* result = nullptr;
    volatile int stage = -1;
};
void ReleaseAllocation(void* payload) {
    auto& context = *static_cast<Allocation*>(payload);
    const int end = context.stage;
    context.stage = -1;
    if (end >= 0) {
        // Both factory funclets read the reused incoming label cell late.
        CodeAt<void(void*, const char*, unsigned)>(0x004b8770u)(context.block,
            reinterpret_cast<const char*>(context.cell), static_cast<unsigned>(end));
    }
}
}
NitrousSound* NitrousSound::Initialize() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile NitrousSound*>(sound);
        fields->unk_1c = 0;
        fields->eligibleCar = nullptr;
        fields->car = nullptr;
        fields->levels = nullptr;
        fields->packedParameters = nullptr;
        fields->unk_4 = 0;
        fields->enabled = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
        fields->carType = 0;
        context.stage = 0;
        fields->table = NFS_AT(rdata_00899664, 0x34);
        sound->fade.Reset();
        fields->effectVoice = nullptr;
        fields->state = 0;
        fields->engineVoice = nullptr;
        fields->controller2 = nullptr;
        context.stage = -1;
    }, ReleaseRemaining, &context);
    return this;
}
void NitrousSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile NitrousSound*>(sound);
        fields->table = NFS_AT(rdata_00899664, 0x34);
        void* const first = fields->effectVoice;
        context.stage = 1;
        if (first != nullptr) sound->ReleaseNode(first);
        // Native loads the second field before clearing the first field.
        void* const second = fields->engineVoice;
        fields->effectVoice = nullptr;
        if (second != nullptr) sound->ReleaseNode(second);
        fields->engineVoice = nullptr;
        context.stage = 0;
        InterpolationLine::Destroy(&sound->fade);
        fields->table = NFS_AT(rdata_008983E8);
        context.stage = 2;
        ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(sound);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseRemaining, &context);
}
NitrousSound* NitrousSound::Create(volatile unsigned& allocationCell) {
    Allocation context{allocationCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Allocation*>(payload);
        const unsigned end = context.cell != 0 ? 1 : 0;
        const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB70));
        context.cell = label;
        context.block = static_cast<NitrousSound*>(Alloc(0x60,
            reinterpret_cast<const char*>(label), end));
        context.stage = static_cast<int>(end);
        NitrousSound* const block = context.block;
        if (block != nullptr) context.result = block->Initialize();
        context.stage = -1;
    }, ReleaseAllocation, &context);
    return context.result;
}
NitrousSound* NitrousSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
void NitrousSound::AttachController(void* item) {
    using Describe = void* NFS_THISCALL(void*);
    auto* const table = *static_cast<Describe***>(item);
    void* const description = table[1](item);
    const unsigned kind = (*static_cast<volatile unsigned*>(description) >> 4) & 0xfffu;
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    if (kind == 2) fields->controller2 = item;
    else if (kind == 7) fields->controller7 = item;
}
void NitrousSound::SetupCar(void* record) {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    const int kind = *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(record) + 0x14);
    fields->eligibleCar = kind == 2 || kind == 3 || kind == 4 || kind == 0xc || kind == 5
        ? record : nullptr;
    void* const kept = fields->eligibleCar;
    fields->car = record;
    fields->carType = *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(kept) + 0xb8);
    fade.Initialize(0, 0, 1, 0);
}
void NitrousSound::InitSfx() {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    void* const packed = fields->packedParameters;
    if (packed != nullptr)
        *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(packed) + 0x3c) = 1;
    fields->enabled = 1;
}
void NitrousSound::ReleaseVoices() {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    void* const first = fields->effectVoice;
    if (first != nullptr) ReleaseNode(first);
    void* const second = fields->engineVoice;
    fields->effectVoice = nullptr;
    if (second != nullptr) ReleaseNode(second);
    fields->engineVoice = nullptr;
}
}  // namespace nfs::audio
