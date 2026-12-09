#include "game/audio/effects/audio_system.h"
#include "game/audio/effects/audio_system_storage.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/state/audio_pool_storage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void CreatePool_465240(int, unsigned, unsigned, const char*);
void bCloseMemoryPool(int);
}
namespace nfs::audio {
void NFS_THISCALL InitializeDriver_4cbcd0(void* sound);

namespace {
template <class T> T& Global(unsigned address) { return *::nfs::OpaqueAt<T>(address); }

unsigned CurrentSoundAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00911FA8);
#else
    return NFS_ADDR(audioSystemStorage.current);
#endif
}

}  // namespace

EAXSound* AudioSystem::Current() {
    return Global<EAXSound*>(CurrentSoundAddress());
}

EAXSound* AudioSystem::PrepareDriverStorage() {
    // The mask is kept opaque: folded with the 0x4000 it becomes 0x567000,
    // a number the original never names.
    const unsigned size =
        (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0 ? ::nfs::Opaque(0x563000u) : 0u) +
        0x4000u;
    kPool->size = size;
    kPool->block =
        ::nfs::memory::HeapAlloc(size, 0x2000u);
    Global<int>(NFS_AT(data_008EE558)) =
        ::nfs::memory::HeapFindFreePool();
    memory::CreatePool_465240(
        Global<int>(NFS_AT(data_008EE558)),
        reinterpret_cast<unsigned>(kPool->block),
        kPool->size,
        reinterpret_cast<const char*>(NFS_AT(rdata_00896800)));
    void* block;
    // 0x004CC3FE uses signed JL, including a negative largest-block word.
    if (static_cast<int>(memory::HeapLargestFreeBlock(
            Global<unsigned>(NFS_AT(data_008EE558)))) >= 0xa8) {
        block = ::nfs::memory::HeapAlloc(
            0xa8u, (Global<unsigned>(NFS_AT(data_008EE558)) & 0xfu) + 0x1000u);
    } else {
        ::nfs::memory::HeapDumpPool(
            Global<int>(NFS_AT(data_008EE558)), 0, 0x7fffffff);
        block = memory::HeapAlloc(0xa8u, 0x1000u);
    }
    EAXSound* const sound = block != nullptr ? EAXSound::Construct(block) : nullptr;
    Global<EAXSound*>(CurrentSoundAddress()) = sound;
    return sound;
}

unsigned __attribute__((naked, noipa)) AudioSystem::Initialize() {
    // The native startup entry tail-calls the driver with the allocated sound
    // in both EAX and ECX; its complete physical reply belongs to the driver.
    asm volatile(
        "call %P[prepare]\n\t"
        "movl %%eax, %%ecx\n\t"
        "jmp %P[driver]\n\t"
        :: [prepare] "i"(&AudioSystem::PrepareDriverStorage),
           [driver] "i"(&InitializeDriver_4cbcd0) : "memory");
}

void AudioSystem::Shutdown() {
    if (Current() != nullptr) {
        Current()->ReleaseParts();
        EAXSound* const sound = Current();
        if (sound != nullptr) {
            auto* const table = *reinterpret_cast<unsigned const volatile* const volatile*>(sound);
            (void)table[0];
            const unsigned char deleteStorage = 1;
            EAXSound::Delete(sound, deleteStorage);
        }
        Global<EAXSound*>(CurrentSoundAddress()) = nullptr;
    }
    if (kPool->block != nullptr) {
        memory::bCloseMemoryPool(Global<int>(NFS_AT(data_008EE558)));
        memory::HeapFree(kPool->block);
        kPool->block = nullptr;
        kPool->size = 0;
    }
}

void AudioSystem::LoadFrontEnd(unsigned completionWord, unsigned contextWord) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 1u) {
        Current()->StartFrontEnd(completionWord, contextWord);
        return;
    }
    reinterpret_cast<void (*)(void*)>(completionWord)(reinterpret_cast<void*>(contextWord));
}

void AudioSystem::LoadInGame(unsigned completionWord, unsigned contextWord) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 1u) {
        Current()->BeginInGame(completionWord, contextWord);
        return;
    }
    reinterpret_cast<void (*)(void*)>(completionWord)(reinterpret_cast<void*>(contextWord));
}

void Shutdown_4d1cd0() { AudioSystem::Shutdown(); }

}  // namespace nfs::audio

NFS_BIND_CODE(0x004cc3a0, nfs::audio::AudioSystem::Initialize);
NFS_DIAGNOSTIC_CODE(0x004cc3a0, nfs::audio::AudioSystem::Initialize);
NFS_BIND_CODE(0x004d1cd0, nfs::audio::Shutdown_4d1cd0);
NFS_DIAGNOSTIC_CODE(0x004d1cd0, nfs::audio::Shutdown_4d1cd0);
