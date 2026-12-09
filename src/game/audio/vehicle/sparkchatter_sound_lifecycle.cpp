#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/sparkchatter_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { SparkChatterSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
// 4F57A5: the outgoing self precedes the independent root-only credit.
__attribute__((naked, noinline)) void DropAsset(SparkChatterSound*, volatile int*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}
SparkChatterSound* SparkChatterSound::Construct() {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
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
    fields->table = ::nfs::audio::kSparkChatterDispatch.Address();
    fields->owner = nullptr;
    fields->node = nullptr;
    fields->unk_30 = 0;
    fields->record = nullptr;
    fields->owner = this;
    fields->matchOwner = &owner;
    fields->storeOwner = &owner;
    fields->unlinkOwner = &owner;
    fields->matchCallback = CodeAddress(0x004ed2f0u);
    fields->unlinkCallback = CodeAddress(0x004da920u);
    fields->attributes = nullptr;
    fields->selected = nullptr;
    return this;
}
void SparkChatterSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile SparkChatterSound*>(context.sound);
        fields->table = ::nfs::audio::kSparkChatterDispatch.Address();
        void* const held = fields->node;
        context.stage = 0;
        context.sound->ReleaseNode(held);
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
SparkChatterSound* SparkChatterSound::Create(unsigned end) {
    const unsigned allocationEnd = end != 0 ? 1 : 0;
    const char* const label = *reinterpret_cast<const char* volatile*>(NFS_AT(data_008EFA7C));
    auto* const sound = static_cast<SparkChatterSound*>(AudioAlloc(
        ::nfs::audio::kPool, 0x74, label, allocationEnd));
    return sound != nullptr ? sound->Construct() : nullptr;
}
SparkChatterSound* SparkChatterSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1) != 0)
        AudioFree(::nfs::audio::kPool, this);
    return this;
}
}  // namespace nfs::audio
