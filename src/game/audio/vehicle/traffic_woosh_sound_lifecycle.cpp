#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { TrafficWooshSound* sound; volatile int stage = -1; };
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
// 4F69A5..69B3: the queue argument is pending before root-only credit.
__attribute__((naked, noinline)) void DropAsset(TrafficWooshSound*, volatile int*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void DeleteWrapper(void* wrapper) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = *static_cast<Delete***>(wrapper);
    table[0](wrapper, 1);
}
}
TrafficWooshSound* TrafficWooshSound::Initialize() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    fields->unk_1c = 0;
    fields->unk_18 = 0;
    fields->car = nullptr;
    fields->levels = nullptr;
    fields->packedParameters = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x24c);
    fields->wrapper = nullptr;
    *reinterpret_cast<volatile unsigned*>(&fields->lastStart) = 0xc1200000u;
    return this;
}
TrafficWooshSound* TrafficWooshSound::Create(unsigned end) {
    const unsigned selectedEnd = end != 0 ? 1u : 0u;
    const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFC50));
    auto* const sound = static_cast<TrafficWooshSound*>(Alloc(0x30,
        reinterpret_cast<const char*>(label), selectedEnd));
    if (sound == nullptr) return nullptr;
    // 4F860D: the inlined constructor has a different selective store order.
    auto* const fields = static_cast<volatile TrafficWooshSound*>(sound);
    fields->enabled = 0;
    fields->unk_04 = 0;
    fields->packedParameters = nullptr;
    fields->levels = nullptr;
    fields->car = nullptr;
    fields->unk_18 = 0;
    fields->unk_1c = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x24c);
    fields->wrapper = nullptr;
    *reinterpret_cast<volatile unsigned*>(&fields->lastStart) = 0xc1200000u;
    return sound;
}
void TrafficWooshSound::ReleaseWrapper() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const held = fields->wrapper;
    if (held != nullptr) DeleteWrapper(held);
    fields->wrapper = nullptr;
}
void TrafficWooshSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile TrafficWooshSound*>(context.sound);
        fields->table = NFS_AT(rdata_00899664, 0x24c);
        void* const held = fields->wrapper;
        context.stage = 0;
        if (held != nullptr) DeleteWrapper(held);
        fields->wrapper = nullptr;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(context.sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
TrafficWooshSound* TrafficWooshSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
}  // namespace nfs::audio
