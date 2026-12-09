#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/carsfx_traffichorn.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct Lifetime { TrafficHornSound* sound; volatile int stage = -1; };
void ReleaseConstructor(void*);
void ReleaseDestructor(void*);
void ReleaseConstructorCredit(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = stage == 1 ? 0 : -1;
    if (stage == 1) InterpolationLine::Destroy(&context.sound->fade);
    else if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    ReleaseConstructor(payload);
}
void ReleaseConstructor(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseConstructorCredit, ReleaseConstructor, payload);
}
void ReleaseDestructorCredit(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
void ReleaseDestructor(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructorCredit, ReleaseDestructor, payload);
}
struct Allocation {
    volatile unsigned& labelCell;
    bool truck;
    TrafficHornSound* volatile block = nullptr;
    TrafficHornSound* result = nullptr;
    volatile int stage = -1;
};
void ReleaseAllocation(void* payload) {
    auto& context = *static_cast<Allocation*>(payload);
    const int end = context.stage;
    context.stage = -1;
    if (end >= 0)
        CodeAt<void(void*, const char*, unsigned)>(0x004b8770u)(context.block,
            reinterpret_cast<const char*>(context.labelCell), static_cast<unsigned>(end));
}
// 4F683A..687D: signed wrapping remainder, line words pending across the
// counter publication and the flag stores. Stage1 precedes sign correction.
__attribute__((naked, noinline)) void InitializeFade(TrafficHornSound*, volatile int*) {
    asm volatile(
        "pushl %%esi\n\tpushl %%edi\n\tmovl 12(%%esp), %%esi\n\t"
        "movl 16(%%esp), %%edi\n\tmovl " NFS_ASM_AT(bss_00914B00, +0x0, 0x00914b00) ", %%ecx\n\t"
        "incl %%ecx\n\tandl $0x80000001, %%ecx\n\tmovl $1, %%eax\n\t"
        "movl $1, (%%edi)\n\tjns 1f\n\tdecl %%ecx\n\torl $-2, %%ecx\n\tincl %%ecx\n\t1:\n\t"
        "pushl $0\n\tpushl %%eax\n\tpushl $0x3f800000\n\t"
        "movl %%ecx, " NFS_ASM_AT(bss_00914B00, +0x0, 0x00914b00) "\n\tpushl $0x3f800000\n\t"
        "leal 0x48(%%esi), %%ecx\n\tmovb %%al, 0x3e(%%esi)\n\t"
        "movl $0, 0x40(%%esi)\n\tmovl $0, 0x2c(%%esi)\n\t"
        "movb $0, 0x3c(%%esi)\n\tmovb $0, 0x3d(%%esi)\n\tmovb $0, 0x64(%%esi)\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tpopl %%edi\n\tpopl %%esi\n\tret"
        : : : "memory");
}
// 4F68E9..68F7: the queue word is pending when the root-only credit arms.
__attribute__((naked, noinline)) void DropAsset(TrafficHornSound*, volatile int*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\tpushl %%eax\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\tret" : : : "memory");
}
}
TrafficHornSound* TrafficHornSound::Initialize() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile TrafficHornSound*>(sound);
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
        context.stage = 0;
        fields->table = NFS_AT(rdata_00899664, 0x20c);
        sound->fade.Reset();
        InitializeFade(sound, &context.stage);
        fields->restedAt = 0;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00914324)) = 0;
        fields->unk_68 = 0;
        context.stage = -1;
    }, ReleaseConstructor, &context);
    return this;
}
void TrafficHornSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile TrafficHornSound*>(sound);
        fields->table = NFS_AT(rdata_00899664, 0x20c);
        context.stage = 0;
        InterpolationLine::Destroy(&sound->fade);
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseDestructor, &context);
}
TrafficHornSound* TrafficHornSound::Create(volatile unsigned& allocationCell, bool truck) {
    Allocation context{allocationCell, truck};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Allocation*>(payload);
        const unsigned end = context.labelCell != 0 ? 1 : 0;
        const unsigned label = *reinterpret_cast<volatile unsigned*>(
            context.truck ? NFS_AT(data_008EFC40) : NFS_AT(data_008EFC30));
        context.labelCell = label;
        auto* const block = static_cast<TrafficHornSound*>(
            Alloc(0x6c, reinterpret_cast<const char*>(label), end));
        context.block = block;
        context.stage = static_cast<int>(end);
        if (block != nullptr) {
            TrafficHornSound* const built = block->Initialize();
            if (context.truck) {
                static_cast<volatile TrafficHornSound*>(block)->table = NFS_AT(rdata_00899B20);
                context.result = block;
            } else context.result = built;
        }
        context.stage = -1;
    }, ReleaseAllocation, &context);
    return context.result;
}
TrafficHornSound* TrafficHornSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
}  // namespace nfs::audio
