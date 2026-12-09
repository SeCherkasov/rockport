#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/effects/eax_sound_tables.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/effects/common_sound.h"
#include "game/audio/effects/frontend_sound.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/thread/cooperative_timers.h"
#include "game/audio/banks/bankslotsystem.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/message/events/hermes_handler.h"
#include "game/memory/legacy/memory.h"

namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::audio {
int SetGroupLevel_81d0a3(int handle, int value);
}  // namespace nfs::audio

namespace nfs::audio {
void ServiceQueuedFiles_661c70();
void Speech_Manager_Destroy();
}  // namespace nfs::audio
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::audio {
namespace {
template <class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template <class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
using ShutDownFn = void NFS_THISCALL(void* self);
using ReleaseFn = void NFS_THISCALL(void* self, int flags);

void ShutDownThroughSlot18(void* object) {
    void** const table = *reinterpret_cast<void***>(object);
    reinterpret_cast<ShutDownFn*>(table[6])(object);
}

void ReleaseThroughSlot0(void* object, int flags) {
    void** const table = *reinterpret_cast<void***>(object);
    reinterpret_cast<ReleaseFn*>(table[0])(object, flags);
}
void SleepFor(void* world, unsigned seconds) {
    AudioSystem::UpdateEncoded(static_cast<EAXSound*>(world), seconds);
}
void PumpLoader() {
    ::nfs::Named<void()>(&::nfs::audio::ServiceQueuedFiles_661c70)();
}
void DrainDevice() {
    ::nfs::Named<void()>(&::nfs::audio::Speech_Manager_Destroy)();
}
void DrainSecond() {
    thread::CooperativeTimers::Service();
}
void CloseChannel(void* object) {
    ::nfs::audio::NFSMixMaster::DestroyMainMap(static_cast<NFSMixMaster*>(object));
}
void ReleaseSlot(void* owner, int index) {
    static_cast<AemsManager*>(owner)->UnloadListing(index);
}
void ResetQueue(void* owner) {
    static_cast<BankSlotSystem*>(owner)->ReleaseBanks();
}
void ReleaseRecord(unsigned handler) {
    ::nfs::message::Unsubscribe(handler);
}
void HeapFree(void* block) {
    ::nfs::Named<void(void*)>(&::nfs::memory::HeapFree)(block);
}
constexpr unsigned kTenthOfASecond = 0x3dcccccdu;
__attribute__((always_inline)) inline void WaitForQuiet() {
    while (NFS_OBJ(bss_00912270, .field_FC) != nullptr || NFS_OBJ(bss_00912270, .field_108) != 0 ||
           NFS_OBJ(bss_00912270, .field_10D) != 0 ||
           NFS_OBJ(bss_00912270, .field_9C) < static_cast<int>(static_cast<unsigned>(NFS_OBJ(bss_00912270, .field_A0)) - 1u)) {
        SleepFor(NFS_OBJ(bss_00911FA8, .field_00), kTenthOfASecond);
        PumpLoader();
    }
}
__attribute__((always_inline)) inline void ResetPoolWords() {
    Global<int>(NFS_AT(bss_00911ED4)) = 0;
    Global<int>(NFS_AT(bss_00911ED4, 0x4)) = 0;
    NFS_OBJ(bss_00911ED4, .field_08[0]) = 0;
    NFS_OBJ(bss_00911ED4, .field_08[1]) = 0;
    NFS_OBJ(bss_00912270, .field_B0) = NFS_OBJ(bss_00912270, .field_B4);
}
__attribute__((always_inline)) inline void DrainRing() {
    void* const head = NFS_OBJ(bss_00912270, .field_BC);
    void* walk = At<void*>(head, 0x00);
    At<void*>(head, 0x00) = head;
    At<void*>(NFS_OBJ(bss_00912270, .field_BC), 0x04) = NFS_OBJ(bss_00912270, .field_BC);
    NFS_OBJ(bss_00912270, .field_C0) = 0;

    while (walk != NFS_OBJ(bss_00912270, .field_BC)) {
        void* const next = At<void*>(walk, 0x00);
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, walk, 0x30, nullptr);
        walk = next;
    }
}
using SetLevelFn = int(int handle, int value);
using CallEachFn = void NFS_THISCALL(void* self);
using SlotFn = void NFS_THISCALL(void* self);
using ReleaseSlotFn = void NFS_THISCALL(void* self, int flag);
constexpr auto kFlagWords = NFS_DATA_LOCATION(data_008EE570);
constexpr unsigned kBit = 12;
}  // namespace

void EAXSound::RestartRace(unsigned flag) {
    auto* const eaxsound = this;
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }
    if (Global<unsigned char>(NFS_AT(data_008EE5BC)) != 0u &&
        Global<void*>(NFS_AT(bss_00911FA8)) != nullptr) {
        auto& masks = SoundChannelFlags::Masks();
        const unsigned standing = *::nfs::Opaque(&masks.requested);
        constexpr unsigned kOne = 1u << kBit;

        if ((standing & kOne) == 0u) {
            *::nfs::Opaque(&masks.previousRequested) = standing;
            *::nfs::Opaque(&masks.previousCollected) = *::nfs::Opaque(&masks.collected);
            *::nfs::Opaque(&masks.requested) = standing | kOne;
            *::nfs::Opaque(&masks.collected) = 0u;

            const unsigned* const words =
                ::nfs::OpaqueAt<const unsigned>(NFS_LOCATION_ADDRESS(kFlagWords));
            unsigned collected = 0u;
            for (unsigned i = 0u; i < 18u; ++i) {
                if (((standing | kOne) & (1u << i)) != 0u) {
                    collected |= words[i];
                }
            }
            *::nfs::Opaque(&masks.collected) = collected;

            for (unsigned i = 0u; i < 13u; ++i) {
                if (i != 0u) {
                    collected = *::nfs::Opaque(&masks.collected);
                }
                const unsigned one_of_i = 1u << i;
                const unsigned previous = *::nfs::Opaque(&masks.previousCollected);
                if (((collected ^ previous) & one_of_i) == 0u) {
                    continue;
                }

                auto* const channel =
                    static_cast<EAXSound*>(Global<void*>(NFS_AT(bss_00911FA8)))->streamManager;
                if (channel == nullptr) {
                    continue;
                }

                void* entry = nullptr;
                if (i == 0u) {
                    entry = channel->streams[1];
                } else if (i == 1u) {
                    entry = channel->streams[0];
                } else if (i == 2u) {
                    entry = channel->streams[2];
                } else {
                    continue;
                }
                if (entry == nullptr) {
                    continue;
                }

                void* const handle = static_cast<unsigned char*>(entry) + 4;
                if ((collected & one_of_i) != 0u) {
                    reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags0();
                } else {
                    reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags1000();
                }
            }
        }
    }
    for (unsigned slot = 0x14u; slot < 0x24u; slot += 4u) {
        void* const stream = eaxsound->streamManager->streams[(slot - 0x14u) / 4u];
        if (stream == nullptr) {
            continue;
        }
        ::nfs::audio::SoundVoiceSlot::Release(At<int>(stream, 0x18));
        ::nfs::audio::SoundVoiceSlot::Release(
            At<int>(eaxsound->streamManager->streams[(slot - 0x14u) / 4u], 0x18));

        void* const held = eaxsound->streamManager->streams[(slot - 0x14u) / 4u];
        ::nfs::audio::AudioLibraryMutex::Enter();
        ::nfs::Named<SetLevelFn>(&::nfs::audio::SetGroupLevel_81d0a3)(At<int>(held, 0x18), 0x1000);
        ::nfs::audio::AudioLibraryMutex::Leave();
    }
    void* const owned = eaxsound->common;
    if (owned != nullptr) {
        void** const table = *reinterpret_cast<void***>(owned);
        reinterpret_cast<ReleaseSlotFn*>(table[0])(owned, 1);
        eaxsound->common = nullptr;
    }
    for (unsigned i = 0u; i < 13u; ++i) {
        if (i == 1u) {
            ::nfs::CodeAt<CallEachFn>(0x004d9540u)(
                Global<void*>(NFS_AT(bss_00911F64)));
            continue;
        }
        void* const manager = ::nfs::OpaqueAt<void*>(NFS_AT(bss_00911F60))[i];
        if (manager == nullptr) {
            continue;
        }
        void** const table = *reinterpret_cast<void***>(manager);
        reinterpret_cast<SlotFn*>(table[6])(manager);   // +0x18
    }

    NFS_OBJ(bss_00911FE4) = 1u;
    NFS_OBJ(bss_00911FE5, .field_00) = static_cast<unsigned char>(flag);
}

void EAXSound::UnloadFrontEndBanks() {
    auto* const eaxsound = this;
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }

    Global<int>(NFS_AT(bss_00911FA4)) = 0;

    WaitForQuiet();

    DrainDevice();
    auto& managers = SoundStateManagerSlots();
    void** const managerEnd = ::nfs::Opaque(managers + kSoundStateManagerSlotCount);
    for (void** slot = ::nfs::Opaque(managers + 0); slot != managerEnd; ++slot) {
        void* const manager = *::nfs::Opaque(slot);
        if (manager != nullptr) {
            ShutDownThroughSlot18(manager);
        }
    }
    {
        void* const object = eaxsound->streamManager;
        if (object != nullptr) {
            ReleaseThroughSlot0(object, 1);
        }
    }
    {
        void* const channel = eaxsound->mainMap;
        eaxsound->streamManager = nullptr;
        if (channel != nullptr) {
            CloseChannel(channel);
        }
    }
    {
        void* const record = eaxsound->unk_60;
        if (record != nullptr) {
            At<unsigned char>(record, 0x04) = 0;
        }
    }
    {
        void* const object = eaxsound->frontEnd;
        if (object != nullptr) {
            ReleaseThroughSlot0(object, 1);
            eaxsound->frontEnd = nullptr;
        }
    }
    {
        void* const object = eaxsound->common;
        if (object != nullptr) {
            ReleaseThroughSlot0(object, 1);
            eaxsound->common = nullptr;
        }
    }
    while (NFS_OBJ(bss_00912270, .field_A0) != 0) {
        ReleaseSlot(reinterpret_cast<void*>(NFS_AT(bss_00912270)), 0);
    }
    ResetQueue(reinterpret_cast<void*>(NFS_AT(bss_00912270, 0xa4)));
    ResetPoolWords();
    NFS_OBJ(bss_00912270, .field_9C) = -1;
    NFS_OBJ(bss_00912270, .field_A0) = 0;
    DrainRing();
    ResetQueue(reinterpret_cast<void*>(NFS_AT(bss_00912270, 0xa4)));
    ResetPoolWords();

    DrainSecond();
}

void EAXSound::UnloadInGameBanks() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }

    Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 1;
    Global<int>(NFS_AT(bss_00911FA4)) = 0;

    WaitForQuiet();

    NFS_OBJ(bss_0091205C, .field_00) = 0;
    {
        const unsigned record = unk_9c;
        if (record != 0) {
            ReleaseRecord(record);
            unk_9c = 0;
        }
    }


    DrainDevice();
    DrainSecond();
    {
        void* const channel = mainMap;
        if (channel != nullptr) {
            CloseChannel(channel);
        }
    }
    {
        void* const manager = NFS_OBJ(bss_00911F60);
        if (manager != nullptr) {
            ShutDownThroughSlot18(manager);
        }
    }
    {
        void* const object = streamManager;
        if (object != nullptr) {
            ReleaseThroughSlot0(object, 1);
        }
        streamManager = nullptr;
    }
    auto& blocks = NamedSoundBlocks();
    void** const blockEnd = ::nfs::Opaque(blocks + kNamedSoundBlockCount);
    for (void** slot = ::nfs::Opaque(blocks + 0); slot != blockEnd; ++slot) {
        void* const block = *::nfs::Opaque(slot);
        if (block != nullptr) {
            HeapFree(block);
        }
        *::nfs::Opaque(slot) = nullptr;
    }
    {
        void* const object = common;
        if (object != nullptr) {
            ReleaseThroughSlot0(object, 1);
            common = nullptr;
        }
    }

    while (NFS_OBJ(bss_00912270, .field_A0) != 0) {
        ReleaseSlot(reinterpret_cast<void*>(NFS_AT(bss_00912270)), 0);
    }
    ResetQueue(reinterpret_cast<void*>(NFS_AT(bss_00912270, 0xa4)));
    ResetPoolWords();
    NFS_OBJ(bss_00912270, .field_9C) = -1;
    NFS_OBJ(bss_00912270, .field_A0) = 0;
    DrainRing();
    ResetQueue(reinterpret_cast<void*>(NFS_AT(bss_00912270, 0xa4)));
    ResetPoolWords();
    DrainSecond();
}
}  // namespace nfs::audio
