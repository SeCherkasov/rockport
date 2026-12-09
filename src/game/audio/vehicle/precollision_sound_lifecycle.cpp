#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/audio/state/audio_resource_labels.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/vehicle/precollision_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "game/message/observer_slots.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime {
    PreCollisionSound* sound;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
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
    PreCollisionSound* volatile block = nullptr;
    PreCollisionSound* result = nullptr;
    volatile int stage = -1;
};
void ReleaseAllocation(void* payload) {
    auto& context = *static_cast<Allocation*>(payload);
    const int end = context.stage;
    context.stage = -1;
    if (end >= 0)
        CodeAt<void(void*, const char*, unsigned)>(0x004b8770u)(context.block,
            reinterpret_cast<const char*>(context.cell), static_cast<unsigned>(end));
}
// Each key remains physically pending across Hash. The first subscription is
// published only after the second key and Hash argument have been pushed.
__attribute__((naked, noinline)) void SubscribeEvents(PreCollisionSound*, volatile int*) {
    asm volatile(
        "pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "movl 16(%%esp), %%esi\n\tmovl 20(%%esp), %%ebx\n\t"
        "pushl $0\n\tpushl %%ecx\n\tmovl %%esp, %%edi\n\t"
        "pushl $" NFS_ASM_AT(frontBarrierPartToken, +0x0, 0x00899654) "\n\tmovl $1, (%%ebx)\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\taddl $4, %%esp\n\t"
        "pushl $" NFS_ASM_CODE(5097536) "\n\tpushl %%esi\n\tmovl %%eax, (%%edi)\n\t"
        "call " NFS_ASM_CODE(5157104) "\n\taddl $16, %%esp\n\t"
        "pushl $0\n\tpushl %%ecx\n\tmovl %%esp, %%edi\n\t"
        "pushl $" NFS_ASM_AT(frontBarrierImpactEvent, +0x0, 0x008987b0) "\n\tmovl %%eax, 0x54(%%esi)\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\taddl $4, %%esp\n\t"
        "pushl $" NFS_ASM_CODE(5138864) "\n\tpushl %%esi\n\tmovl %%eax, (%%edi)\n\t"
        "call " NFS_ASM_CODE(5157104) "\n\taddl $16, %%esp\n\t"
        "movl %%eax, 0x58(%%esi)\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tret"
        : : : "memory");
}
}
PreCollisionSound* PreCollisionSound::Initialize() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile PreCollisionSound*>(sound);
        fields->unk_1c = 0;
        fields->unk_18 = nullptr;
        fields->car = nullptr;
        fields->levels = nullptr;
        fields->packedParameters = nullptr;
        fields->unk_04 = 0;
        fields->enabled = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
        fields->unk_24 = 0;
        context.stage = 0;
        fields->table = NFS_AT(rdata_00899664);
        sound->fade.Reset();
        SubscribeEvents(sound, &context.stage);
        fields->wrapper = nullptr;
        fields->cooldown = 0;
        fields->elapsed = 0;
        context.stage = -1;
    }, ReleaseRemaining, &context);
    return this;
}
void PreCollisionSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile PreCollisionSound*>(sound);
        fields->table = NFS_AT(rdata_00899664);
        const unsigned first = fields->barrierListener;
        context.stage = 1;
        if (first != 0) message::Unsubscribe(first);
        const unsigned second = fields->hitListener;
        if (second != 0) message::Unsubscribe(second);
        void* const wrapper = fields->wrapper;
        if (wrapper != nullptr) {
            using Delete = void NFS_THISCALL(void*, unsigned);
            auto* const table = *static_cast<Delete***>(wrapper);
            table[0](wrapper, 1);
        }
        fields->wrapper = nullptr;
        context.stage = 0;
        InterpolationLine::Destroy(&sound->fade);
        fields->table = NFS_AT(rdata_008983E8);
        context.stage = 2;
        ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(sound);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseRemaining, &context);
}
PreCollisionSound* PreCollisionSound::Create(volatile unsigned& allocationCell) {
    Allocation context{allocationCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Allocation*>(payload);
        const unsigned end = context.cell != 0 ? 1 : 0;
        const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB60));
        context.cell = label;
        context.block = static_cast<PreCollisionSound*>(Alloc(0x5c,
            reinterpret_cast<const char*>(label), end));
        context.stage = static_cast<int>(end);
        PreCollisionSound* const block = context.block;
        if (block != nullptr) context.result = block->Initialize();
        context.stage = -1;
    }, ReleaseAllocation, &context);
    return context.result;
}
PreCollisionSound* PreCollisionSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
}  // namespace nfs::audio
