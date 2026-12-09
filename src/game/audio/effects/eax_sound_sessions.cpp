#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/audio/speech/speech_manager.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/sim/world.h"
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/music/pursuit_music_control.h"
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
#include "game/race/parameters/race_parameters.h"

namespace nfs::array {
void ReleaseAllTables();
}  // namespace nfs::array
namespace nfs::audio {
int NFS_STDCALL Select_4b0af0(int mode);
int Snd_System_ReInit();
void LoadCommonIngameFiles_4cf010();
}  // namespace nfs::audio
namespace nfs::audio {
void CSTATEMGR_AICar_QueueSlots();
}  // namespace nfs::audio
namespace nfs::leaf18 {
void* NFS_THISCALL FindTagged_4d92a0(void* self, int key);
}  // namespace nfs::leaf18

namespace nfs::audio {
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

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
inline void** VtableOf(void* self) {
    return *reinterpret_cast<void***>(self);
}
using LabelledAllocFn = void*(unsigned size, const char* name);
using MapOperationFn = void NFS_THISCALL(void* mixer, int value);
using PublishDeviceFn = int();
using LoadCommonFn = void();
using SelectFn = int NFS_STDCALL(int mode);
using ReleaseTablesFn = void();
using DrainFn = void NFS_THISCALL(void*);
using ScreenSlotFn = void NFS_THISCALL(void*);
using DisposeFn = void NFS_THISCALL(void*, int);
using RefreshFn = void();
using OwnerFn = void* NFS_THISCALL(void*, unsigned);
using PostFn = void NFS_THISCALL(void*, int);
using LookupFn = void* NFS_THISCALL(void*, int);
}  // namespace

void EAXSound::StartFrontEnd(unsigned completionWord, unsigned contextWord) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    Global<int>(NFS_AT(bss_00911FA4)) = 0;
    thread::CooperativeTimers::Service();
    auto* const sound = static_cast<EAXSound*>(NFS_OBJ(bss_00911FA8, .field_00));
    Global<int>(NFS_AT(bss_00911FA0)) = 2;
    sound->previousMode = sound->mode;
    sound->mode = 1;
    ::nfs::audio::AemsManager::Global()->ResetLoads();
    void* const manager = ::nfs::CodeAt<LabelledAllocFn>(0x004b8700u)(
        0x24u, reinterpret_cast<const char*>(NFS_AT(rdata_00897980)));
    if (manager != nullptr) {
        static_cast<SoundStreamManager*>(manager)->Initialize();
    }
    streamManager = static_cast<StreamManagerStorage*>(manager);
    static_cast<SoundStreamManager*>(manager)->BuildBuffers(2);
    auto& masks = SoundChannelFlags::Masks();
    if ((::nfs::Opaque(*::nfs::Opaque(&masks.requested)) & 0x20000u) == 0) {
        *::nfs::Opaque(&masks.requested) = 0u;
        *::nfs::Opaque(&masks.collected) = 0u;
        *::nfs::Opaque(&masks.previousRequested) = 0u;
        *::nfs::Opaque(&masks.previousCollected) = 0u;
    }
    InitializeFrontEnd();
    CommonSound* const common = this->common;
    auto* const commonTable = *reinterpret_cast<unsigned const volatile* const volatile*>(common);
    (void)commonTable[1];
    static_cast<CommonSound*>(common)->Start();
    FrontEndSound* const front = frontEnd;
    auto* const frontTable = *reinterpret_cast<unsigned const volatile* const volatile*>(front);
    (void)frontTable[1];
    static_cast<FrontEndSound*>(front)->Start();
    ::nfs::audio::NFSMixMaster::CreateMainMap(static_cast<NFSMixMaster*>(mainMap), 0);
    ::nfs::CodeAt<MapOperationFn>(0x004f1f60u)(mainMap, 0);
    NFS_OBJ(bss_00912270, .field_04) =
        reinterpret_cast<::NfsCodePtr>(completionWord);
    NFS_OBJ(bss_00912270, .field_08) = reinterpret_cast<void*>(contextWord);
    thread::CooperativeTimers::Service();
}

void EAXSound::BeginInGame(unsigned completionWord, unsigned contextWord) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }


    Global<unsigned>(NFS_AT(bss_00911FA4)) = 0u;
    Global<unsigned char>(NFS_AT(bss_00911FF8)) = 1u;

    void* manager = ::nfs::CodeAt<LabelledAllocFn>(0x004b8700u)(
        0x24u, reinterpret_cast<const char*>(NFS_AT(rdata_00897980)));
    if (manager != nullptr) {
        static_cast<SoundStreamManager*>(manager)->Initialize();
    }
    streamManager = static_cast<StreamManagerStorage*>(manager);
    void* const modeRecord = Global<void*>(NFS_AT(bss_0091CF90));
    if ((At<unsigned char>(modeRecord, 0x12c) & 0x4u) != 0u &&
        At<unsigned char>(modeRecord, 0x00) == 2u) {
        static_cast<SoundStreamManager*>(manager)->BuildBuffers(3);
        unk_64 = 1;
    } else {
        static_cast<SoundStreamManager*>(manager)->BuildBuffers(0);
        unk_64 = 0;
    }
    void* const record = Global<void*>(NFS_AT(bss_0091CF90));
    NFS_OBJ(bss_0091205C, .field_00) = 1u;
    Global<unsigned char>(NFS_AT(bss_00911FF9)) = 0u;
    unk_24 = reinterpret_cast<unsigned>(At<unsigned char*>(record, 0x10) + 0x4c);

    void* const holder = driverWrapper;
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0u;
    } else {
        const int number =
            At<int>(At<void*>(Global<void*>(NFS_AT(bss_00911FA8)), 0x24), 0x24);
        At<int>(holder, 0x14) = number;
        ::nfs::Named<SelectFn>(&::nfs::audio::Select_4b0af0)(number);
        ::nfs::Named<PublishDeviceFn>(&::nfs::audio::Snd_System_ReInit)();
    }
    auto* const world = static_cast<EAXSound*>(Global<void*>(NFS_AT(bss_00911FA8)));
    world->previousMode = world->mode;
    world->mode = 5;

    ::nfs::audio::AemsManager::Global()->ResetLoads();
    ::nfs::Named<ReleaseTablesFn>(&::nfs::array::ReleaseAllTables)();

    ::nfs::ZeroWordsBlock(SoundLoadListings::Records(),
                          SoundLoadListings::kCapacity * sizeof(SoundLoadRecord) /
                              sizeof(unsigned));

    SelectLocale();
    int set;
    if (unk_64 == 1) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0u;
        set = 3;
    } else {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 1u;
        set = 1;
    }
    SpeechManager::Initialize(set);
    ::nfs::Named<LoadCommonFn>(&::nfs::audio::LoadCommonIngameFiles_4cf010)();

    auto& masks = SoundChannelFlags::Masks();
    if ((*::nfs::Opaque(&masks.requested) & 0x20000u) == 0u) {
        *::nfs::Opaque(&masks.requested) = 0u;
        *::nfs::Opaque(&masks.collected) = 0u;
        *::nfs::Opaque(&masks.previousRequested) = 0u;
        *::nfs::Opaque(&masks.previousCollected) = 0u;
    }

    ::nfs::StoreWord<unsigned>(&NFS_OBJ(bss_00912270, .field_04), 0, completionWord);
    ::nfs::StoreWord<unsigned>(&NFS_OBJ(bss_00912270, .field_08), 0, contextWord);

}

void EAXSound::StartNewGamePlay() {
    void* const self = this;
    auto* const eaxsound = this;
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }
    auto& masks = SoundChannelFlags::Masks();
    if (Global<unsigned char>(NFS_AT(data_008EE5BC)) != 0 &&
        Global<void*>(NFS_AT(bss_00911FA8)) != nullptr &&
        (*::nfs::Opaque(&masks.requested) & 0x1000u) == 0) {
        const unsigned raised = *::nfs::Opaque(&masks.requested) | 0x1000u;
        *::nfs::Opaque(&masks.previousRequested) = *::nfs::Opaque(&masks.requested);
        *::nfs::Opaque(&masks.previousCollected) = *::nfs::Opaque(&masks.collected);
        *::nfs::Opaque(&masks.requested) = raised;
        *::nfs::Opaque(&masks.collected) = 0;
        unsigned wanted = 0;
        const unsigned* const routingMasks =
            ::nfs::OpaqueAt<const unsigned>(NFS_AT(data_008EE570));
        for (int bit = 0; bit < 0x12; ++bit) {
            if ((raised & (1u << bit)) != 0) {
                wanted |= routingMasks[bit];
            }
        }
        *::nfs::Opaque(&masks.collected) = wanted;

        for (int index = 0; index < 0xd; ++index) {
            const unsigned live = *::nfs::Opaque(&masks.collected);
            const unsigned bit = 1u << index;
            if (((live ^ *::nfs::Opaque(&masks.previousCollected)) & bit) == 0) {
                continue;
            }
            auto* const owner = static_cast<EAXSound*>(Global<void*>(NFS_AT(bss_00911FA8)))->streamManager;
            if (owner == nullptr) {
                continue;
            }
            unsigned offset = 0;
            if (index == 0) {
                offset = 0x18;
            } else if (index == 1) {
                offset = 0x14;
            } else if (index == 2) {
                offset = 0x1c;
            } else {
                continue;
            }
            void* const channel = owner->streams[(offset - 0x14u) / 4u];
            if (channel == nullptr) {
                continue;
            }
            if ((live & bit) != 0) {
                reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(Byte(channel, 4))->SetFlags0();
            } else {
                reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(Byte(channel, 4))->SetFlags1000();
            }
        }
    }

    unsigned counted = 0;
    if (NFS_OBJ(bss_00911FF9) != 0) {
        void* const pending = eaxsound->common;
        if (pending != nullptr) {
            reinterpret_cast<DisposeFn*>(VtableOf(pending)[0])(pending, 1);
            eaxsound->common = nullptr;
        }
        for (unsigned slot = 0x14; slot < 0x24; slot += 4) {
            void* const screen = eaxsound->streamManager->streams[(slot - 0x14u) / 4u];
            if (screen == nullptr || slot == 0x18) {
                continue;
            }
            ::nfs::audio::SoundVoiceSlot::Release(At<int>(screen, 0x18));
            ::nfs::audio::SoundVoiceSlot::Release(
                At<int>(eaxsound->streamManager->streams[(slot - 0x14u) / 4u], 0x18));
        }
        for (int index = 0; index < 0xd; ++index) {
            if (index == 1) {
                ::nfs::CodeAt<DrainFn>(0x004d9540u)(
                    Global<void*>(NFS_AT(bss_00911F64)));
                continue;
            }
            void* const screen =
                ::nfs::OpaqueAt<void*>(NFS_AT(bss_00911F60))[index];
            if (screen != nullptr) {
                reinterpret_cast<ScreenSlotFn*>(VtableOf(screen)[6])(screen);
            }
        }
        void* const keeper = eaxsound->mainMap;
        if (*static_cast<unsigned char*>(Byte(keeper, 0x34)) != 0) {
            ::nfs::audio::NFSMixMaster::DestroyMainMap(static_cast<NFSMixMaster*>(keeper));
        }
        ::nfs::OpaqueAt<BankSlotSystem>(NFS_AT(bss_00912270, 0xa4))->ReleaseBanks();
        NFS_OBJ(bss_00912270, .field_B0) = NFS_OBJ(bss_00912270, .field_B4);
        NFS_OBJ(bss_00911ED4, .field_08[1]) = 0;
        Global<unsigned>(NFS_AT(bss_00911ED4)) = 0;
        Global<unsigned>(NFS_AT(bss_00911ED4, 0x4)) = 0;
        NFS_OBJ(bss_00911ED4, .field_08[0]) = 0;
    } else {
        counted = NFS_OBJ(bss_00911ED4, .field_08[1]);
    }
    if (eaxsound->unk_64 != 1) {
        ++counted;
        NFS_OBJ(bss_00911ED4, .field_08[1]) = counted;
    }
    ::nfs::Named<RefreshFn>(&::nfs::audio::CSTATEMGR_AICar_QueueSlots)();
    ::nfs::audio::AemsManager::Global()->InitializeSlots(static_cast<unsigned char>(NFS_OBJ(bss_00911FF9) == 0));

    const unsigned char settled = NFS_OBJ(bss_00911FFA, .field_00);
    NFS_OBJ(bss_00911FF9) = 1;
    Global<unsigned>(NFS_AT(bss_009142A4)) = 0;
    Global<unsigned>(NFS_AT(bss_009142A0)) = 0;
    if (settled == 0) {
        NFS_OBJ(bss_00911FFA, .field_00) = 1;
        void* entry = nullptr;
        if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) != nullptr) {
            entry = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
        } else {
            entry = ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(
                Global<void*>(::nfs::race::PublishedRaceDatabase::Address())));
        }
        if (entry == nullptr) {
            eaxsound->previousMode = eaxsound->mode;
            eaxsound->mode = 7;
            const int state = ::nfs::sim::SimulationWorld::UserMode();
            ::nfs::audio::NFSMixMaster::CreateMainMap(static_cast<NFSMixMaster*>(eaxsound->mainMap),
                                               state == 1 ? 2 : 0);
        } else {
            const int kind = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType());
            if (kind == 2) {
                eaxsound->previousMode = eaxsound->mode;
                eaxsound->mode = 2;
                const int state = ::nfs::sim::SimulationWorld::UserMode();
                ::nfs::audio::NFSMixMaster::CreateMainMap(static_cast<NFSMixMaster*>(eaxsound->mainMap),
                                                   state == 1 ? 3 : 1);
            } else {
                void* const owner = ::nfs::CodeAt<OwnerFn>(0x004aeaa0u)(
                    self, 0x40010010u);
                if (owner != nullptr) {
                    ::nfs::audio::PursuitMusicControl::RestartRace(
                        static_cast<::nfs::audio::SFXObj_PFEATrax*>(owner));
                }
                eaxsound->previousMode = eaxsound->mode;
                eaxsound->mode = kind == 8 ? 6 : 5;
                const int state = ::nfs::sim::SimulationWorld::UserMode();
                ::nfs::audio::NFSMixMaster::CreateMainMap(static_cast<NFSMixMaster*>(eaxsound->mainMap),
                                                   state == 1 ? 2 : 0);
            }
        }
    }

    InitializeInGame();
    ::nfs::CodeAt<PostFn>(0x004f1f60u)(eaxsound->mainMap, 0);
    if (Global<void*>(NFS_AT(bss_00911F64)) != nullptr &&
        ::nfs::CodeAt<LookupFn>(0x004d9680u)(Global<void*>(NFS_AT(bss_00911F64)), 0) !=
            nullptr) {
        void* const found = ::nfs::Named<LookupFn>(&::nfs::leaf18::FindTagged_4d92a0)(
            ::nfs::CodeAt<LookupFn>(0x004d9680u)(Global<void*>(NFS_AT(bss_00911F64)), 0),
            1);
        if (found != nullptr) {
            if (eaxsound->unk_64 == 1) {
                At<unsigned>(found, 0x114) |= 2u;
            } else {
                At<unsigned>(found, 0x114) &= ~2u;
            }
        }
    }
    NFS_OBJ(bss_00911F9C, .field_00) = 1;
}

using AttachSpeechFn = void(int which, void* object, int sub);
using RandomSeedFn = unsigned(int range);
using NotifyManagerFn = void NFS_THISCALL(void* manager, unsigned value);
using ScheduleTaskFn = unsigned NFS_THISCALL(
    void* schedule, unsigned key, void* task, unsigned kind,
    unsigned count, unsigned low, unsigned high);
void EAXSound::AttachObject(void* object, int kind, int sub) {
    auto* const eaxsound = this;
    if (kind == 7) {
        ::nfs::CodeAt<AttachSpeechFn>(0x007040a0u)(0, object, sub);
        return;
    }
    if (kind != 0) {
        return;
    }
    switch (sub) {
    case 1:
        ::nfs::CodeAt<AttachSpeechFn>(0x007040a0u)(1, object, 1);
        return;
    case 5:
    case 6:
        ::nfs::CodeAt<AttachSpeechFn>(0x007040a0u)(0, object, sub);
        return;
    case 7: {
        void* const first = eaxsound->frontEnd;
        if (first != nullptr) {
            static_cast<FrontEndSound*>(first)->source = object;
        }
        void* const second = eaxsound->common;
        if (second != nullptr) {
            static_cast<CommonSound*>(second)->AttachSource(object, 7);
        }
        return;
    }
    default:
        return;
    }
}

void EAXSound::InitializeInGame() {
    auto* const eaxsound = this;
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    void* const block = ::nfs::memory::runtime::Allocate(0x30);
    struct CommonConstruction {
        CommonSound* allocation;
        EAXSound* owner;
        unsigned const volatile* table;
        volatile bool pending;
    } common{static_cast<CommonSound*>(block), eaxsound, nullptr, true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& work = *static_cast<CommonConstruction*>(payload);
            if (work.allocation != nullptr) {
                work.allocation->Initialize();
            }
            static_cast<volatile EAXSound*>(work.owner)->common = work.allocation;
            // Native 4c7546 captures the table before disarming allocation credit.
            work.table = reinterpret_cast<unsigned const volatile*>(
                *reinterpret_cast<volatile unsigned*>(Opaque(work.allocation)));
            work.pending = false;
        },
        [](void* payload) {
            auto& work = *static_cast<CommonConstruction*>(payload);
            if (work.pending) {
                work.pending = false;
                ::nfs::memory::runtime::Release(work.allocation);
            }
        }, &common);
    (void)common.table[1];
    common.allocation->Start();
    NFS_OBJ(bss_00911FE0) =
        ::nfs::CodeAt<RandomSeedFn>(0x0045da30u)(-1);
    int skipped = -1;
    if (NFS_OBJ(bss_00911FF8) == 0) {
        skipped = 1;
    }
    NFS_OBJ(bss_00911FF8) = 0;
    void** const managers = ::nfs::OpaqueAt<void*>(NFS_AT(bss_00911F60));
    for (int i = 0; i < 13; ++i) {
        if (i == skipped) {
            continue;
        }
        void* const manager = managers[i];
        if (manager != nullptr) {
            Slot<NotifyManagerFn>(manager, 0x8)(manager, eaxsound->mode);
        }
    }
    unk_a0 = reinterpret_cast<void*>(::nfs::CodeAt<ScheduleTaskFn>(0x00647dd0u)(
        Global<sim::Scheduler*>(NFS_ADDR(sim::SchedulerPublication()))->workers[0],
        0xf2d10992u,
        &signature, 6, 1, 0, 0));
}
}  // namespace nfs::audio
