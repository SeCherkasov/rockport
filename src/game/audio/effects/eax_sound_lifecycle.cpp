#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/runtime/flow/manager.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/audio/effects/eax_sound_tables.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "game/audio/effects/common_sound.h"
#include "game/audio/effects/frontend_sound.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/thread/cooperative_timers.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/runtime_memory.h"
#include <new>
#include "game/attrib/collections/collection_handle.h"
namespace nfs::audio {
int Shutdown_81b93c();
void ServiceQueuedFiles_661c70();
namespace {
template <class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template <class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

void ReleasePart(void*& field) {
    void* const held = field;
    if (held == nullptr) {
        return;
    }
    Slot<void NFS_THISCALL(void*, int)>(held, 0)(held, 1);
    field = nullptr;
}
}  // namespace

EAXSound* EAXSound::Construct(void* storage) {
    auto* const sound = ::new (storage) EAXSound;
    sound->vtable = NFS_AT(rdata_008969B0, 0x8);
    sound->unk_94 = nullptr;
    sound->unk_98 = nullptr;
    sound->driverWrapper = nullptr;
    sound->unk_44 = 0;
    sound->unk_45 = 0;
    sound->mode = 0;
    sound->previousMode = 0;
    sound->unk_80 = nullptr;
    sound->unk_68 = 0;
    sound->unk_10 = 0;
    sound->unk_24 = 0;
    sound->unk_90 = 0;
    sound->secondaryVtable = NFS_AT(rdata_008969B0);
    sound->unk_64 = 0;
    sound->unk_4c = 0;
    sound->unk_0d = 1;
    sound->unk_0f = 0;
    sound->unk_1c = 0;
    sound->unk_0e = 0;
    sound->unk_5c = nullptr;
    sound->unk_58 = nullptr;
    sound->stitchPlayback = nullptr;
    sound->unk_60 = nullptr;
    sound->mainMap = nullptr;
    sound->unk_0c = 0;
    sound->unk_9c = 0;
    sound->unk_28 = 0;
    sound->unk_a0 = nullptr;
    sound->signature = 0xf2d10992u;
    return sound;
}

void EAXSound::ReleaseParts() {
    const int phase = NFS_OBJ(publishedGameFlow, .state);
    if (phase == 3 || phase == 6) {
        if (phase == 3) UnloadFrontEndBanks();
        else UnloadInGameBanks();
        Global<void*>(NFS_AT(bss_00911FCC)) = nullptr;
        Global<void*>(NFS_AT(bss_00911FC8)) = nullptr;
    }
    void* const held = driverWrapper;
    if (held != nullptr) {
        Shutdown_81b93c();
        void* block = At<void*>(held, 4);
        if (block != nullptr) {
            memory::HeapFree(block);
            At<void*>(held, 4) = nullptr;
        }
        block = At<void*>(held, 8);
        if (block != nullptr) {
            memory::runtime::Release(block);
            At<void*>(held, 8) = nullptr;
        }
    }
    ReleasePart(unk_5c);
    ReleasePart(unk_58);
    ReleasePart(driverWrapper);
    ReleasePart(unk_80);
    ReleasePart(stitchPlayback);
    void* const tail = unk_60;
    if (tail != nullptr) {
        // 0x004E1E50 is an empty destructor; only its storage is released.
        memory::runtime::Release(tail);
        unk_60 = nullptr;
    }
}
int EAXSound::ShutdownFrame() {
    NFS_OBJ(bss_0091205C, .field_00) = 0;

    auto& managers = SoundStateManagerSlots();
    void** bank = ::nfs::Opaque(managers + 0);
    void** const bank_end = ::nfs::Opaque(managers + kSoundStateManagerSlotCount);
    do {
        void* const object = *bank;
        if (object != nullptr) {
            Slot<void NFS_THISCALL(void*)>(object, 0x18)(object);
        }
        ++bank;
    } while (bank < bank_end);

    for (;;) {
        if (Global<unsigned>(NFS_AT(bss_00912270, __builtin_offsetof(::nfs::copy::Bss_00912270, field_FC))) == 0 &&
            Global<unsigned>(NFS_AT(bss_00912270, __builtin_offsetof(::nfs::copy::Bss_00912270, field_108))) == 0 &&
            Global<unsigned char>(NFS_AT(bss_00912270, __builtin_offsetof(::nfs::copy::Bss_00912270, field_10D))) == 0 &&
            Global<int>(NFS_AT(bss_00912270, __builtin_offsetof(::nfs::copy::Bss_00912270, field_9C))) >= static_cast<int>(Global<unsigned>(NFS_AT(bss_00912270, __builtin_offsetof(::nfs::copy::Bss_00912270, field_A0))) - 1u)) {
            break;
        }
        AudioSystem::UpdateEncoded(AudioSystem::Current(),
                                              0x3dcccccdu);
        ::nfs::audio::ServiceQueuedFiles_661c70();
    }

    void* const owned = mainMap;
    if (owned != nullptr) {
        ::nfs::audio::NFSMixMaster::DestroyMainMap(static_cast<NFSMixMaster*>(owned));
    }
    void* const other = ::nfs::audio::CurrentNISRevManager();
    if (other != nullptr) {
        ::nfs::audio::CloseNISRevs_4b45c0(other);
    }
    return thread::CooperativeTimers::ServiceWithNativeReply();
}

void EAXSound::Destroy() {
    static_cast<volatile EAXSound*>(this)->vtable = NFS_AT(rdata_008969B0, 0x8);
    struct Work {
        EAXSound* owner;
        volatile bool pending;
    } work{this, true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<Work*>(payload);
            auto* const sound = work.owner;
            ReleaseBucketTable_70ffa0(&::nfs::audio::SharedSpeechCache());
            // +0x98 is read only after all callbacks for +0x94 have completed.
            for (unsigned index = 0; index != 2; ++index) {
                void*& field = index == 0 ? sound->audioAttributes : sound->localeHandle;
                void* const instance = field;
                if (instance != nullptr) {
                    ::nfs::attrib::HandleRelease(
              reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
                    ::nfs::memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 0);
                    void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
                    Slot<void NFS_THISCALL(void*, void*, unsigned, unsigned)>(allocator, 4)(
                        allocator, instance, 0x14u, 0);
                    field = nullptr;
                }
            }
            ReleasePart(sound->unk_5c);
            ReleasePart(sound->unk_58);
            ReleasePart(sound->driverWrapper);
            void* const shared = ::nfs::audio::CurrentNISRevManager();
            if (shared != nullptr) {
                Slot<void NFS_THISCALL(void*, int)>(shared, 0)(shared, 1);
            }
            static_cast<volatile EAXSound*>(sound)->vtable = NFS_AT(soundObjectBaseDispatch);
            work.pending = false;
        },
        [](void* payload) {
            auto& work = *static_cast<Work*>(payload);
            if (work.pending) {
                work.pending = false;
                // Native 0x0086B6E0 restores only this base table on unwind.
                static_cast<volatile EAXSound*>(work.owner)->vtable =
                    NFS_AT(soundObjectBaseDispatch);
            }
        }, &work);
}

EAXSound* EAXSound::Delete(EAXSound* sound, const volatile unsigned char& flags) {
    sound->Destroy();
    if ((flags & 1u) != 0 && Opaque(sound) != nullptr) {
        memory::HeapFree(sound);
    }
    return sound;
}
}  // namespace nfs::audio
