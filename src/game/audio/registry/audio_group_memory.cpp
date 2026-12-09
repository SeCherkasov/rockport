#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using AllocateHook = void*(unsigned size);
using ProviderAllocate = void* NFS_THISCALL(void* allocator, unsigned size, void* note);
using ProviderFree = void NFS_THISCALL(void* allocator, void* block, int flag);
} // namespace

void AudioGroupRegistry::InstallMemoryCallbacks(unsigned allocatorWord,
                                                const unsigned* noteWords) {
    Global<unsigned>(NFS_AT(bss_009C29B4)) = allocatorWord;
    NFS_OBJ(bss_009C29B8) = noteWords[0];
    NFS_OBJ(bss_009C29BC) = noteWords[1];
    NFS_OBJ(bss_009C29C0) = noteWords[2];
    NFS_OBJ(bss_009C2988) = reinterpret_cast<unsigned>(&AllocateFromProvider);
    NFS_OBJ(bss_009C298C) = reinterpret_cast<unsigned>(&FreeThroughProvider);
}

void* AudioGroupRegistry::Allocate(unsigned size) {
    AllocateHook* const hook = Global<AllocateHook*>(NFS_AT(bss_009C2988));
    if (hook == nullptr) {
        return nullptr;
    }
    return hook(size);
}

// The default hook is void. Tail-dispatch without a mismatched C++ int call,
// passing its incidental EAX back unchanged; only the absent-hook path is zero.
int AudioGroupRegistry::Free(void*) {
    asm volatile("mov %[hook],%%eax\n\ttest %%eax,%%eax\n\tje 1f\n\tjmp *%%eax\n1:\tret"
        : : [hook] "m"(*reinterpret_cast<const unsigned*>(NFS_AT(bss_009C298C)))
        : "eax", "cc", "memory");
}

void* AudioGroupRegistry::AllocateFromProvider(unsigned size) {
    void* const allocator = NFS_OBJ(bss_009C29B4);
    if (allocator == nullptr) {
        return nullptr;
    }
    return Slot<ProviderAllocate>(allocator, 0)(
        allocator, size, reinterpret_cast<void*>(NFS_AT(bss_009C29B8)));
}

void AudioGroupRegistry::FreeThroughProvider(void* block) {
    void* const allocator = NFS_OBJ(bss_009C29B4);
    if (allocator != nullptr) {
        Slot<ProviderFree>(allocator, 4)(allocator, block, 0);
    }
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082bf50, nfs::audio::AudioGroupRegistry::InstallMemoryCallbacks);
NFS_DIAGNOSTIC_CODE(0x0082bf50, nfs::audio::AudioGroupRegistry::InstallMemoryCallbacks);
NFS_BIND_CODE(0x00829480, nfs::audio::AudioGroupRegistry::Allocate);
NFS_DIAGNOSTIC_CODE(0x00829480, nfs::audio::AudioGroupRegistry::Allocate);
NFS_BIND_CODE(0x0082a110, nfs::audio::AudioGroupRegistry::Allocate);
NFS_DIAGNOSTIC_CODE(0x0082a110, nfs::audio::AudioGroupRegistry::Allocate);
NFS_BIND_CODE(0x008294a0, nfs::audio::AudioGroupRegistry::Free);
NFS_DIAGNOSTIC_CODE(0x008294a0, nfs::audio::AudioGroupRegistry::Free);
NFS_BIND_CODE(0x0082a130, nfs::audio::AudioGroupRegistry::Free);
NFS_DIAGNOSTIC_CODE(0x0082a130, nfs::audio::AudioGroupRegistry::Free);
NFS_BIND_CODE(0x0082bf10, nfs::audio::AudioGroupRegistry::AllocateFromProvider);
NFS_DIAGNOSTIC_CODE(0x0082bf10, nfs::audio::AudioGroupRegistry::AllocateFromProvider);
NFS_BIND_CODE(0x0082bf30, nfs::audio::AudioGroupRegistry::FreeThroughProvider);
NFS_DIAGNOSTIC_CODE(0x0082bf30, nfs::audio::AudioGroupRegistry::FreeThroughProvider);
