#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/carsfx_turbo.h"
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "game/audio/legacy/cpathline.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { TurboSound* sound; volatile int stage = -1; };
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = stage > 0 && stage < 4 ? stage - 1 : -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) InterpolationLine::Destroy(reinterpret_cast<InterpolationLine*>(context.sound->fade));
    else if (stage == 2) cPathLine::Destroy(reinterpret_cast<cPathLine*>(context.sound->stages));
    else if (stage == 3) context.sound->average.Destroy();
    else if (stage == 4) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
// 4F5614: Average's capacity is pending before stage2 becomes live.
__attribute__((naked, noinline)) void InitializeAverage(TurboSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl $3\n\t.cfi_adjust_cfa_offset 4\n\taddl $0x100, %%ecx\n\t"
        "movl $2, (%%edx)\n\tcall " NFS_ASM_CODE(6669632) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// 4F56C0: self is pending before independent root-only stage4.
__attribute__((naked, noinline)) void DropAsset(TurboSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $4, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
struct Allocation {
    volatile unsigned& cell;
    TurboSound* volatile raw = nullptr;
    TurboSound* result = nullptr;
    volatile int stage = -1;
};
void ReleaseAllocation(void* payload) {
    auto& context = *static_cast<Allocation*>(payload);
    const int end = context.stage;
    context.stage = -1;
    if (end >= 0) CodeAt<void(void*, const char*, unsigned)>(0x004b8770u)(
        context.raw, reinterpret_cast<const char*>(context.cell), static_cast<unsigned>(end));
}
}
TurboSound* TurboSound::Construct() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile TurboSound*>(sound);
        fields->voiceToken = 0;
        fields->source = nullptr;
        fields->car = nullptr;
        fields->levels = nullptr;
        fields->packedParameters = nullptr;
        fields->unk_04 = 0;
        fields->enabled = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
        fields->kind = 0;
        context.stage = 0;
        fields->table = ::nfs::audio::kTurboSoundDispatch.Address();
        reinterpret_cast<InterpolationLine*>(sound->fade)->Reset();
        context.stage = 1;
        cPathLine::Construct(sound->stages);
        InitializeAverage(sound, &context.stage);
        fields->blowoffVoice = nullptr;
        fields->loopVoice = nullptr;
        fields->unk_28 = 0;
        fields->flourishing = 0;
        fields->sourceStamp = 0;
        fields->blowoffRecord = nullptr;
        fields->engine = nullptr;
        fields->state = 0;
        fields->attributes = nullptr;
        context.stage = -1;
    }, ReleaseRemaining, &context);
    return this;
}
void TurboSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile TurboSound*>(sound);
        fields->table = ::nfs::audio::kTurboSoundDispatch.Address();
        context.stage = 3;
        sound->ReleaseVoices();
        context.stage = 2;
        sound->average.Destroy();
        context.stage = 1;
        cPathLine::Destroy(reinterpret_cast<cPathLine*>(sound->stages));
        context.stage = 0;
        InterpolationLine::Destroy(reinterpret_cast<InterpolationLine*>(sound->fade));
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseRemaining, &context);
}
TurboSound* TurboSound::Create(volatile unsigned& allocationCell) {
    Allocation context{allocationCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Allocation*>(payload);
        const unsigned end = context.cell != 0 ? 1 : 0;
        const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFA6C));
        context.cell = label;
        context.raw = static_cast<TurboSound*>(Alloc(0x138, reinterpret_cast<const char*>(label), end));
        context.stage = static_cast<int>(end);
        TurboSound* const raw = context.raw;
        if (raw != nullptr) context.result = raw->Construct();
        context.stage = -1;
    }, ReleaseAllocation, &context);
    return context.result;
}
TurboSound* TurboSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0) Free(this);
    return this;
}
}  // namespace nfs::audio
