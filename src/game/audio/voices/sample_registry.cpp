#include "game/audio/voices/sample_registry.h"
#include "game/audio/state/vehicle_sound_registries.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/array/destroy.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"

namespace nfs::array {
void ReserveSampleRegistry(void* storage, unsigned capacity);
}

namespace nfs::audio {
// This sample registry is built through the void array callback; the native
// constructor still returns the original element address in full EAX.
__attribute__((naked, noipa))
void NFS_THISCALL InitializeSampleRegistryElement(void*) {
    asm volatile("movl %%ecx,%%eax\n\txorl %%ecx,%%ecx\n\t"
                 "movl %%ecx,%c[storage](%%eax)\n\t"
                 "movl %%ecx,%c[capacity](%%eax)\n\t"
                 "movl %%ecx,%c[count](%%eax)\n\t"
                 "movl $%c[dispatch],(%%eax)\n\tret"
                 : : [storage] "i"(offsetof(SampleRegistry, samples)),
                     [capacity] "i"(offsetof(SampleRegistry, capacity)),
                     [count] "i"(offsetof(SampleRegistry, count)),
                     [dispatch] "i"(kSampleRegistryDispatch.Immediate()) : "memory");
}

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace {
alignas(16) SampleRegistry registries[sampleRegistryCount]{};
}
#endif

SampleRegistry* SampleRegistries() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<SampleRegistry*>(0x00913c50u);
#else
    return registries;
#endif
}

namespace {
void ReleaseSampleRegistries(void* storage) {
    array::DestroyElements(storage, sizeof(SampleRegistry), sampleRegistryCount,
                          &array::Destroy<array::Vtables_4c9240>);
}
void ReleaseStaticSampleRegistries() { ReleaseSampleRegistries(SampleRegistries()); }

struct ReserveSampleRegistries {
    SampleRegistry* registries;
    volatile bool completed = false;

    static void Reserve(void* payload) {
        auto& operation = *static_cast<ReserveSampleRegistries*>(payload);
        for (unsigned index = 0; index < sampleRegistryCount; ++index) {
            array::ReserveSampleRegistry(operation.registries + index, SampleRegistry::inlineCapacity);
        }
        operation.completed = true;
    }

    static void ReleaseOnUnwind(void* payload) {
        auto& operation = *static_cast<ReserveSampleRegistries*>(payload);
        if (!operation.completed) ReleaseSampleRegistries(operation.registries);
    }
};

__attribute__((force_align_arg_pointer))
int InitializeStaticSampleRegistries() {
    auto* const registries = SampleRegistries();
    array::ConstructElements(registries, sizeof(SampleRegistry), sampleRegistryCount,
                             &InitializeSampleRegistryElement,
                             &array::Destroy<array::Vtables_4c9240>);
    // Native 4CCBE0 arms its all-elements cleanup only after construction.
    ReserveSampleRegistries operation{registries};
    platform::RunWithRuntimeCleanup(&ReserveSampleRegistries::Reserve,
                                    &ReserveSampleRegistries::ReleaseOnUnwind, &operation);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseStaticSampleRegistries);
}
}  // namespace

// 0x004C6D40, 69 bytes. Registers `self` in the per-kind array at
// 0x00913C50 (stride 0x74; vtable, block +0x4, capacity +0x8, count +0xC):
// when full it grows to the capacity its slot +0xC names for one more
// (0x004C0140, thiscall `ret 0x4`), then `self` is stored at the end unless
// that address is null. Answers the new count. Thiscall, `ret 0x4`.
using CapacityFn = unsigned NFS_THISCALL(void* array, unsigned wanted);
unsigned NFS_THISCALL Register_4c6d40(void* self, int kind) {
    auto* const samples = FindSampleRegistry(static_cast<unsigned>(kind));
    if (samples == nullptr) return 0;
    auto* const array = reinterpret_cast<unsigned char*>(samples);
    const unsigned count = samples->count;
    if (count > samples->capacity || count >= 0x3fffffffu) {
        __builtin_trap();
    }
    if (count >= samples->capacity) {
        const unsigned capacity =
            reinterpret_cast<CapacityFn* const*>(samples->dispatch)[3](array, count + 1);
        nfs::array::ReserveSampleRegistry(array, capacity);
    }
    // Growth publishes the returned block/capacity at 0x004C0170/73.
    // Reload both after its callbacks before publishing one more element.
    const unsigned used = samples->count;
    const unsigned base = reinterpret_cast<unsigned>(samples->samples);
    if (samples->samples == nullptr || used >= samples->capacity ||
        used >= 0x3fffffffu || base > 0xffffffffu - (used + 1u) * 4u) {
        __builtin_trap();
    }
    void** const end = reinterpret_cast<void**>(
        base + used * 4u);
    if (end != nullptr) {
        *end = self;
    }
    const unsigned grown = samples->count + 1;
    samples->count = grown;
    return grown;
}

// 0x004C69E0: ECX receiver, two unread stack words, ret 8.
// Only this allocator callback uses the sample vector's inline storage.
void* NFS_THISCALL SampleInlineData_4c69e0(void* self, unsigned, unsigned) {
    return static_cast<SampleRegistry*>(self)->inlineSamples;
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x004c69e0, nfs::audio::SampleInlineData_4c69e0);
NFS_DIAGNOSTIC_CODE(0x004c69e0, nfs::audio::SampleInlineData_4c69e0);

NFS_BIND_CODE(0x004cb950, nfs::audio::InitializeSampleRegistryElement);
NFS_DIAGNOSTIC_CODE(0x004cb950, nfs::audio::InitializeSampleRegistryElement);

NFS_BIND_CODE(0x00885710, nfs::audio::InitializeStaticSampleRegistries);
NFS_DIAGNOSTIC_CODE(0x00885710, nfs::audio::InitializeStaticSampleRegistries);

NFS_BIND_CODE(0x004c6d40, nfs::audio::Register_4c6d40);
NFS_DIAGNOSTIC_CODE(0x004c6d40, nfs::audio::Register_4c6d40);
