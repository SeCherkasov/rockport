#include "game/audio/nis/sound_channel_flags.h"
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/effects/eax_sound_tables.h"
#include "game/audio/effects/sound_channel_limit_storage.h"
#include "game/audio/effects/world_audio_update_gate.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/music/pursuit_music_control.h"
#include "game/audio/connections/car_sound_connection.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/effects/audio_system.h"
#include "game/time/clock.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void RedistributeRequests_714410();
}  // namespace nfs::attrib
namespace nfs::audio {
unsigned char g_EAXIsPaused();
void SndCamera_UpdateCameras();
void* Slot_6ff2d0(int index);
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);
void NFS_THISCALL NFSMixMaster_InitMixMap(void*, void*);
void NFS_THISCALL NFSMixMaster_ProcessMixMap(void*, unsigned, unsigned);
void Update_709a70(unsigned);
}  // namespace nfs::audio
namespace nfs::sim {
bool NFS_THISCALL RemoveTask_642f60(void*, void*);
}
namespace nfs::sweep24 {
void* ForEachRegistered_4c0ba0(void (*visit)(void*));
}
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
}  // namespace nfs::frontend



// EAXSound_Update, zEAXSound.obj.

namespace nfs::audio {
namespace {

// Edge latches and ticker readings used only by the audio frame update.
struct StreamUpdateTiming {
    std::uint8_t starvationActive;
    std::uint8_t pooledLoadActive;
    std::uint8_t readWaitActive;
    std::uint8_t unused;
    std::uint32_t starvationStart;
    std::uint32_t readWaitStart;
    std::uint32_t pooledLoadStart;
};
static_assert(offsetof(StreamUpdateTiming, starvationActive) == 0x0);
static_assert(offsetof(StreamUpdateTiming, pooledLoadActive) == 0x1);
static_assert(offsetof(StreamUpdateTiming, readWaitActive) == 0x2);
static_assert(offsetof(StreamUpdateTiming, starvationStart) == 0x4);
static_assert(offsetof(StreamUpdateTiming, readWaitStart) == 0x8);
static_assert(offsetof(StreamUpdateTiming, pooledLoadStart) == 0xc);
static_assert(sizeof(StreamUpdateTiming) == 0x10);

constinit StreamUpdateTiming streamUpdateTiming{};

volatile StreamUpdateTiming& UpdateTiming() {
    return streamUpdateTiming;
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// The context's concrete template provider is outside this owner.
using PokeContextFn = void NFS_THISCALL(void*);

// Slot 4 receives the original float word, without an x87 transport load.
using ScreenFrameFn = void NFS_THISCALL(void*, unsigned);

// Slot 5 of a screen's own table, nothing on the stack.
using ScreenDoneFn = void NFS_THISCALL(void*);

// Slot 5 of the tables at `[this+0x58]` and `[this+0x5c]`, one stack word.
using EndFrameFn = void NFS_THISCALL(void*, int);


}  // namespace

// 0x004D0610. thiscall with one stack word -- `ret 0x4`. The word is the
// float that everything below is paced by.
__attribute__((noinline)) void AudioSystem::UpdateEncoded(EAXSound* eaxsound, unsigned elapsedBits) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }
    float elapsed;
    std::memcpy(&elapsed, &elapsedBits, sizeof(elapsed));
    // 0x004D0630: the mask takes C0 and C2, and `jnp` leaves the odd parity
    // of `less` on the branch that returns -- so this is a plain `<`, and an
    // unordered pair walks on.
    if (elapsed < Global<const float>(NFS_AT(sharedFloatZero))) {
        return;
    }

    int gate = Global<int>(NFS_AT(bss_00911FA0));
    if (gate != 0) {
        gate = static_cast<int>(static_cast<unsigned>(gate) - 1u);
        Global<int>(NFS_AT(bss_00911FA0)) = gate;
        if (gate < 0) {
            Global<int>(NFS_AT(bss_00911FA0)) = 0;
        }
        return;
    }
    if (NFS_OBJ(bss_00911F9C, .field_00) != 0) {
        NFS_OBJ(bss_00911F9C, .field_00) = 0;
        return;
    }
    if (detail::worldAudioUpdateGate != 0) {
        return;
    }

    auto& timing = UpdateTiming();
    if (NFS_OBJ(bss_00911F94, .field_00) != 0) {
        if (timing.readWaitActive == 1) {
            const unsigned closed = ::nfs::time::ReadTicker();
            ::nfs::time::TickerDifference_45ce70(timing.readWaitStart,
                                               closed);
            const unsigned opened = ::nfs::time::ReadTicker();
            timing.readWaitActive = 0;
            timing.readWaitStart = opened;
        }
    } else if (timing.readWaitActive == 0) {
        timing.readWaitActive = 1;
        const unsigned closed = ::nfs::time::ReadTicker();
        ::nfs::time::TickerDifference_45ce70(timing.readWaitStart,
                                           closed);
        timing.readWaitStart = ::nfs::time::ReadTicker();
    }

    if (NFS_OBJ(bss_00911E98, .field_00) == 1) {
        if (timing.starvationActive == 0) {
            timing.starvationActive = 1;
            timing.starvationStart = ::nfs::time::ReadTicker();
        }
    } else if (timing.starvationActive == 1) {
        const unsigned closed = ::nfs::time::ReadTicker();
        ::nfs::time::TickerDifference_45ce70(timing.starvationStart,
                                           closed);
        timing.starvationActive = 0;
    }

    if (NFS_OBJ(bss_00911EC0, .field_00) == 1) {
        if (timing.pooledLoadActive == 0) {
            timing.pooledLoadStart = ::nfs::time::ReadTicker();
        }
        timing.pooledLoadActive = 1;
    } else {
        if (timing.pooledLoadActive == 1) {
            ::nfs::frontend::SecondsSinceReading(timing.pooledLoadStart);
        }
        timing.pooledLoadActive = 0;
    }

    if (NFS_OBJ(bss_00911FE4) != 0) {
        void* const held = eaxsound->unk_a0;
        if (held != nullptr) {
            ::nfs::sim::RemoveTask_642f60(
                Global<sim::Scheduler*>(NFS_ADDR(sim::SchedulerPublication()))->workers[0],
                held);
        }
        Global<unsigned>(NFS_AT(bss_009142A4)) = 0;
        Global<unsigned>(NFS_AT(bss_009142A0)) = 0;
        ::nfs::audio::NFSMixMaster::EmptyMainMap(static_cast<NFSMixMaster*>(eaxsound->mainMap));
        eaxsound->InitializeInGame();
        NFSMixMaster_InitMixMap(eaxsound->mainMap, nullptr);
        if (::nfs::audio::Slot_6ff2d0(1) != nullptr) {
            ::nfs::CodeAt<PokeContextFn>(0x006ff7b0u)(
                ::nfs::audio::Slot_6ff2d0(1));
        }
        void* const owner =
            Lookup_4aeaa0(0x40010010u);
        if (owner != nullptr) {
            ::nfs::audio::PursuitMusicControl::RestartRace(
                static_cast<::nfs::audio::SFXObj_PFEATrax*>(owner));
            if (eaxsound->unk_64 == 1) {
                At<unsigned>(owner, 0x114) |= 2u;
            } else {
                At<unsigned>(owner, 0x114) &= ~2u;
            }
        }
        // 0x004D0818 clears the limits, then 0x004D081A clears a separate flag.
        ::nfs::FillWords(SoundChannelLimitWords(), 0, kSoundChannelLimitCount);
        NFS_OBJ(bss_00911FE4) = 0;
        SoundChannelFlags::Apply(0, 1, reinterpret_cast<void*>(NFS_AT(rdata_00897964)));
        return;
    }

    if (NFS_OBJ(bss_00911FE5, .field_00) != 0) {
        if (::nfs::audio::CurrentNISRevManager() != nullptr) {
            static_cast<NISRevManager*>(::nfs::audio::CurrentNISRevManager())->Start321Reving();
        }
        NFS_OBJ(bss_00911FE5, .field_00) = 0;
    }
    if (SoundChannelLimitWords()[kRedistributionRequestChannel] != 0) {
        ::nfs::attrib::RedistributeRequests_714410();
    }
    ::nfs::audio::AemsManager::Global()->Update();
    ::nfs::audio::SndCamera_UpdateCameras();
    if (::nfs::audio::CurrentNISRevManager() != nullptr) {
        UpdateNISRevs_4c5770(::nfs::audio::CurrentNISRevManager(), elapsedBits);
    }
    if (*static_cast<unsigned char*>(Byte(eaxsound->mainMap, 0x34)) == 1) {
        void* const second = eaxsound->stitchPlayback;
        if (second != nullptr) {
            Update_4cab00(second, elapsedBits);
        }
        Update_709a70(elapsedBits);
        void* const early = eaxsound->unk_58;
        if (early != nullptr) {
            reinterpret_cast<EndFrameFn*>(VtableOf(early)[5])(early, 0);
        }
        // 0x004D08BE: the sum is narrowed by the `fstp DWORD` that stores it.
        Global<float>(NFS_AT(bss_009142DC)) = Global<float>(NFS_AT(bss_009142DC)) + elapsed;
        ::nfs::StoreWordAt(NFS_AT(bss_009142D8), elapsedBits);
        auto& managers = SoundStateManagerSlots();
        void** const screens = ::nfs::Opaque(managers + 0);
        void** const past = ::nfs::Opaque(managers + kSoundStateManagerSlotCount);
        for (void** screen = screens; screen < past; ++screen) {
            if (*screen == nullptr) {
                continue;
            }
            const unsigned paced =
                ::nfs::audio::g_EAXIsPaused() != 0 ? 0u : elapsedBits;
            reinterpret_cast<ScreenFrameFn*>(VtableOf(*screen)[4])(*screen,
                                                                   paced);
        }
        if (eaxsound->mainMap != nullptr) {
            NFSMixMaster_ProcessMixMap(eaxsound->mainMap, elapsedBits,
                                               Global<unsigned>(NFS_AT(bss_009142B4)));
        }
        for (void** screen = screens; screen < past; ++screen) {
            if (*screen != nullptr) {
                reinterpret_cast<ScreenDoneFn*>(VtableOf(*screen)[5])(*screen);
            }
        }
        void* const late = eaxsound->unk_5c;
        if (late != nullptr) {
            reinterpret_cast<EndFrameFn*>(VtableOf(late)[5])(late, 0);
        }
    }

    eaxsound->previousMode = eaxsound->mode;
    if (NFS_OBJ(bss_00912270, .field_FC) == nullptr &&
        NFS_OBJ(bss_00912270, .field_108) == 0 &&
        NFS_OBJ(bss_00912270, .field_10D) == 0 &&
        NFS_OBJ(bss_00912270, .field_9C) >= static_cast<int>(static_cast<unsigned>(NFS_OBJ(bss_00912270, .field_A0)) - 1u)) {
        ::nfs::sweep24::ForEachRegistered_4c0ba0(
            ::nfs::Named<void(void*)>(&::nfs::audio::CarSoundConn_SetAssetsLoaded));
    }
    ::nfs::audio::SoundCallbackRegistry::Dispatch();
}

// Keep the float-mangled entry and raw stack word. MinGW lowers a C++
// float/memcpy adapter through FLD/FSTP before the disabled-audio guard.
__attribute__((naked, noipa)) void NFS_THISCALL EAXSound_Update(void*, float) {
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push DWORD PTR [esp+4]\n\t"
        "push ecx\n\t"
        "call %c0\n\t"
        "add esp,8\n\t"
        "ret 4\n\t"
        ".att_syntax prefix"
        : : "i"(&AudioSystem::UpdateEncoded) : "memory");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d0610, nfs::audio::EAXSound_Update);
NFS_DIAGNOSTIC_CODE(0x004d0610, nfs::audio::EAXSound_Update);
