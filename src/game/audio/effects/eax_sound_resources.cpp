#include "game/audio/speech/speech_manager.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/containers/linked_list.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/memory/runtime_memory.h"
#include "game/text/game_language.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/effects/common_sound.h"
#include "game/audio/effects/frontend_sound.h"
#include "game/attrib/instances/attrib.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::sweep26 {
void RegisterStates();
}  // namespace nfs::sweep26
namespace nfs::audio {
void RegisterSFX();
containers::RingLinks* ClearSoundClassRegistries();
namespace {
template <class T> T& Global(unsigned address) {
    return *OpaqueAt<T>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(*static_cast<void**>(object)) + offset);
}
void* AllocateAttribute() {
    ::nfs::memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 1);
    void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
    return Slot<void* NFS_THISCALL(void*, unsigned, unsigned)>(allocator, 0)(allocator, 0x14u, 0);
}
struct AttributeConstruction {
    void* allocation;
    void* result;
    EAXSound* owner;
    unsigned localeIndex;
    volatile bool pending;
};
void ReleasePendingAttribute(void* payload) {
    auto& work = *static_cast<AttributeConstruction*>(payload);
    if (work.pending) {
        work.pending = false;
        // Six locale funclets and the two initialization funclets share this
        // cdecl allocation cleanup, including its null-allocation contract.
        CodeAt<void(void*, unsigned)>(0x004abcc0u)(work.allocation, 0x14u);
    }
}
void ConstructSystemAttribute(void* payload) {
    auto& work = *static_cast<AttributeConstruction*>(payload);
    if (work.allocation != nullptr) {
        work.result = CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned, unsigned)>(0x004b8a10u)(
            work.allocation, 0x7e4b0ed2u, 0, 0);
    }
    work.pending = false;
}
void ConstructDefaultLocale(void* payload) {
    auto& work = *static_cast<AttributeConstruction*>(payload);
    if (work.allocation != nullptr) {
        void* reference = CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned)>(0x00454810u)(
            work.owner->audioAttributes, 0xc243117cu, 0);
        if (reference == nullptr) {
            reference = attrib::DefaultValuePtr(0xc);
        }
        void* const collection = static_cast<attrib::CollectionRef*>(reference)->ResolveOrDefault();
        work.result = CodeAt<void* NFS_THISCALL(void*, void*, unsigned, void*)>(0x004abcf0u)(
            work.allocation, collection, 0, nullptr);
    }
    work.pending = false;
}
}  // namespace

void EAXSound::SelectLocale() {
    void* const old = localeHandle;
    if (old != nullptr) {
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(old));
        ::nfs::memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 0);
        void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
        Slot<void NFS_THISCALL(void*, void*, unsigned, unsigned)>(allocator, 4)(allocator, old, 0x14u, 0);
        localeHandle = nullptr;
    }
    const int language = Global<int>(NFS_AT(bss_00926064)) != 0
        ? Global<int>(NFS_AT(bss_009260A8)) : ::nfs::text::GameLanguage::Current();
    unsigned index;
    switch (language) {
    case 1:
        index = 1;
        break;
    case 2:
        index = 2;
        break;
    case 3:
        index = 3;
        break;
    case 4:
        index = 4;
        break;
    case 10:
        index = 5;
        break;
    default:
        index = 0;
        break;
    }
    AttributeConstruction work{AllocateAttribute(), nullptr, this, index, true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<AttributeConstruction*>(payload);
            if (work.allocation != nullptr) {
                void* const instance = work.owner->audioAttributes;
                void* reference;
                if (work.localeIndex != 0) {
                    reference = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x004abec0u)(instance, work.localeIndex);
                } else {
                    reference = CodeAt<void* NFS_THISCALL(void*, unsigned, unsigned)>(0x00454810u)(
                        instance, 0xc243117cu, 0);
                    if (reference == nullptr) {
                        reference = attrib::DefaultValuePtr(0xc);
                    }
                }
                void* const collection = static_cast<attrib::CollectionRef*>(reference)->ResolveOrDefault();
                work.result = CodeAt<void* NFS_THISCALL(void*, void*, unsigned, void*)>(0x004abcf0u)(
                    work.allocation, collection, 0, nullptr);
            }
            // 4AEF56 is still protected; credit ends after publication.
            static_cast<volatile EAXSound*>(work.owner)->localeHandle = work.result;
            work.pending = false;
        }, ReleasePendingAttribute, &work);
}

void EAXSound::InitializeResources() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    AttributeConstruction work{AllocateAttribute(), nullptr, this, 0, true};
    platform::RunWithRuntimeCleanup(ConstructSystemAttribute, ReleasePendingAttribute, &work);
    static_cast<volatile EAXSound*>(this)->audioAttributes = work.result;
    SelectLocale();
    AemsManager::Global()->Initialize();
    InitCache_70f500(&::nfs::audio::SharedSpeechCache(), 0x50000u);
    ClearSoundClassRegistries();
    sweep26::RegisterStates();
    RegisterSFX();
}

void EAXSound::InitializeFrontEnd() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    if (audioAttributes == nullptr) {
        AttributeConstruction work{AllocateAttribute(), nullptr, this, 0, true};
        platform::RunWithRuntimeCleanup(ConstructSystemAttribute, ReleasePendingAttribute, &work);
        static_cast<volatile EAXSound*>(this)->audioAttributes = work.result;
    }
    if (localeHandle == nullptr) {
        AttributeConstruction work{AllocateAttribute(), nullptr, this, 0, true};
        platform::RunWithRuntimeCleanup(ConstructDefaultLocale, ReleasePendingAttribute, &work);
        static_cast<volatile EAXSound*>(this)->localeHandle = work.result;
    }
    struct CommonConstruction {
        CommonSound* allocation;
        volatile bool pending;
    };
    CommonConstruction commonWork{static_cast<CommonSound*>(::nfs::memory::runtime::Allocate(0x30u)), true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<CommonConstruction*>(payload);
            if (work.allocation != nullptr) {
                work.allocation->Initialize();
            }
            work.pending = false;
        },
        [](void* payload) {
            auto& work = *static_cast<CommonConstruction*>(payload);
            if (work.pending) {
                work.pending = false;
                ::nfs::memory::runtime::Release(work.allocation);
            }
        }, &commonWork);
    static_cast<volatile EAXSound*>(this)->common = commonWork.allocation;
    struct FrontConstruction {
        FrontEndSound* allocation;
        volatile bool pending;
    };
    FrontConstruction frontWork{static_cast<FrontEndSound*>(::nfs::memory::runtime::Allocate(0x100u)), true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<FrontConstruction*>(payload);
            if (work.allocation != nullptr) {
                work.allocation->Initialize();
            }
            work.pending = false;
        },
        [](void* payload) {
            auto& work = *static_cast<FrontConstruction*>(payload);
            if (work.pending) {
                work.pending = false;
                ::nfs::memory::runtime::Release(work.allocation);
            }
        }, &frontWork);
    static_cast<volatile EAXSound*>(this)->frontEnd = frontWork.allocation;
    SelectLocale();
    SpeechManager::Initialize(2);
    Global<int>(NFS_AT(bss_00911FE0)) = CodeAt<unsigned(int)>(0x0045da30u)(-1);
    unk_24 = reinterpret_cast<unsigned>(*reinterpret_cast<unsigned char**>(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x10) + 0x4c);
    ++NFS_OBJ(bss_00911ED4, .field_08[1]);
    AemsManager::Global()->InitializeSlots(1);
    void* listener = NFS_OBJ(bss_00911F60);
    if (listener != nullptr) {
        Slot<void NFS_THISCALL(void*, unsigned)>(listener, 8)(listener, mode);
    }
    listener = NFS_OBJ(bss_00911F64);
    if (listener != nullptr) {
        Slot<void NFS_THISCALL(void*, unsigned)>(listener, 8)(listener, mode);
    }
}
}  // namespace nfs::audio
