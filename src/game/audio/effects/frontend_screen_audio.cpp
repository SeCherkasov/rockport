#include "game/frontend/original_data/pause_display_options_package.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/original_data/audio_screen_names.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void* Slot_6ff2d0(int index);
}  // namespace nfs::audio
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str


namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Kept opaque so that -O3 cannot fold the fixed words into one another.
template <class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// 0x004519D0 and 0x004522F0, cdecl, one stack word each, bare `ret`:
// Attrib::StringHash32 and StringHash64 (the answer in edx:eax).
using Hash32Fn = unsigned(const char* text);
using Hash64Fn = unsigned long long(const char* text);
// 0x00460BF0, cdecl, one stack word: bStringHash.
using ScreenHashFn = unsigned(const char* text);
// 0x004B9080, cdecl, three stack words, bare `ret`: the channel flag setter.
using ChannelFlagFn = void(unsigned char enable, int bit,
                           const char* name);
// 0x006FF2D0, cdecl, one stack word: the speech module by index.
using SpeechModuleFn = void*(int index);
// 0x006FF7B0, thiscall, no stack words (a tail jump to 0x004B2580).
using PurgeSpeechFn = void NFS_THISCALL(void* module);

// The thirty-nine screen names, in the order the original lays its table
// out; InGameAnyMovie.fng stands three times and InGameAnyTutorial.fng
// twice, and a lookup always stops at the first.
namespace screen_names = ::nfs::frontend::audio_screen_names;

const unsigned kScreenNames[39] = {
    screen_names::kPauseMain.Address(),
    screen_names::kPauseOptions.Address(),
    NFS_AT(rdata_00897438),
    screen_names::kPhotoMode.Address(),
    screen_names::kEaTrax.Address(),
    screen_names::kFadeScreen.Address(),
    screen_names::kSmsMessage.Address(),
    NFS_AT(rdata_008948F8),
    screen_names::kSixDaysLater.Address(),
    NFS_AT(rdata_008973C8),
    screen_names::kInGameMovie.Address(),
    screen_names::kPausePerformanceTuning.Address(),
    screen_names::kInGameMain.Address(),
    screen_names::kInGameDialog.Address(),
    screen_names::kWidescreenInGameMovie.Address(),
    screen_names::kInGameMovie.Address(),
    NFS_AT(rdata_0089733C),
    screen_names::kFrontendMovie.Address(),
    screen_names::kWidescreenFrontendMovie.Address(),
    NFS_AT(rdata_00897304),
    NFS_AT(rdata_0089733C),
    NFS_AT(rdata_008972F4),
    NFS_AT(rdata_008972E4),
    NFS_AT(rdata_008972D8),
    NFS_AT(rdata_008972C4),
    NFS_AT(rdata_008972AC),
    NFS_AT(rdata_00897298),
    screen_names::kWidescreenLoading.Address(),
    NFS_AT(rdata_00897274),
    NFS_AT(rdata_00897260),
    NFS_AT(rdata_00897248),
    screen_names::kPostRaceMilestoneRewards.Address(),
    screen_names::kPostRacePursuit.Address(),
    NFS_AT(raceStartEventToken),
    screen_names::kMilestones.Address(),
    screen_names::kBounty.Address(),
    screen_names::kRaceSheet.Address(),
    screen_names::kPauseController.Address(),
    NFS_AT(pausePcDisplayOptionsPackageName),
};

struct ScreenIdentity {
    unsigned long long hash64;
    unsigned hash32;
    const char* name;
};

// One inlined copy of the channel flag setter 0x004B9080 for a bit above
// ten, where its +0x28 guard cannot fire and is gone. CheckOwner is false
// in the copies that run while the sound owner at 0x00911FA8 is already
// known to be there (the switch head dereferenced it). The early outs never
// dereference anything, so a failed test in the first of two copies may
// fall through to the second: the second asks the readiness byte again.
template <unsigned Bit, bool CheckOwner>
__attribute__((always_inline)) inline void SetChannelFlag(
    bool enable) {
    if (Global<unsigned char>(NFS_AT(data_008EE5BC)) == 0u) {
        return;
    }
    if (CheckOwner && Global<void*>(NFS_AT(bss_00911FA8)) == nullptr) {
        return;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }
    auto& masks = SoundChannelFlags::Masks();
    const unsigned mask = *::nfs::Opaque(&masks.requested);
    constexpr unsigned kOne = 1u << Bit;
    // Nothing to do when the bit already stands the way it is asked to.
    if ((mask & kOne) != 0u && enable) {
        return;
    }
    if ((mask & kOne) == 0u && !enable) {
        return;
    }

    *::nfs::Opaque(&masks.previousRequested) = mask;
    *::nfs::Opaque(&masks.previousCollected) = *::nfs::Opaque(&masks.collected);
    const unsigned changed = enable ? (mask | kOne) : (mask & ~kOne);
    *::nfs::Opaque(&masks.requested) = changed;
    *::nfs::Opaque(&masks.collected) = 0u;

    // The eighteen words at 0x008EE570, one per bit; the original walks
    // them from 0x008EE574 with [edx-0x4] for the first.
    const unsigned* words = reinterpret_cast<const unsigned*>(NFS_AT(data_008EE570, 0x4));
    asm("" : "+r"(words));
    unsigned collected = 0u;
    for (int i = 0; i < 18; ++i) {
        if ((changed & (1u << i)) != 0u) {
            collected |= words[i - 1];
        }
    }
    *::nfs::Opaque(&masks.collected) = collected;

    for (unsigned i = 0u; i < 13u; ++i) {
        collected = *::nfs::Opaque(&masks.collected);
        const unsigned one = 1u << i;
        if (((collected ^ *::nfs::Opaque(&masks.previousCollected)) & one) == 0u) {
            continue;
        }
        void* const channel = At<void*>(Global<void*>(NFS_AT(bss_00911FA8)), 0x80);
        if (channel == nullptr) {
            continue;
        }
        void* entry = nullptr;
        if (i == 0u) {
            entry = At<void*>(channel, 0x18);
        } else if (i == 1u) {
            entry = At<void*>(channel, 0x14);
        } else if (i == 2u) {
            entry = At<void*>(channel, 0x1c);
        } else {
            continue;
        }
        if (entry == nullptr) {
            continue;
        }
        void* const handle = static_cast<unsigned char*>(entry) + 4;
        if ((collected & one) != 0u) {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags0();
        } else {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(handle)->SetFlags1000();
        }
    }
}

// Preserve all 39 hash64/hash32 pairs and the discarded input-name hash
// before choosing the first matching screen. Repeated names remain distinct.
int ResolveScreenIndex(const char* name) {
    const unsigned key = ::nfs::Named<Hash32Fn>(&::nfs::HashString)(name);
    ScreenIdentity screens[39];
    for (int i = 0; i < 39; ++i) {
        const char* const screen =
            reinterpret_cast<const char*>(kScreenNames[i]);
        screens[i].hash64 =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(screen);
        screens[i].hash32 =
            ::nfs::Named<Hash32Fn>(&::nfs::HashString)(screen);
        screens[i].name = screen;
    }
    ::nfs::Named<ScreenHashFn>(&::nfs::str::Hash)(name);

    int index = -1;
    for (int i = 0; i < 39; ++i) {
        if (key == screens[i].hash32) {
            index = i;
            break;
        }
    }

    return index;
}

// Capture the sound owner after the hash callbacks; channel transitions below
// retain their own fresh readiness, owner, mask and stream reads.
void ApplyScreenChannelState(bool enable, const char* name, int index) {
    void* const owner = Global<void*>(NFS_AT(bss_00911FA8));
    if (At<int>(owner, 0x70) == 1) {
        if (index == 10 || index >= 14) {
            SetChannelFlag<11, false>(enable);
        }
        return;
    }

    const auto flag = &SoundChannelFlags::Apply;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 11:
    case 37:
    case 38:
        At<unsigned char>(owner, 0x28) = enable;
        flag(enable, 1, name);
        return;
    case 3:
        flag(enable, 1, name);
        return;
    case 4:
    case 5:
    case 6:
    case 7:
    case 13:
        return;
    case 8:
        flag(enable, 1, name);
        flag(enable, 0, name);
        return;
    case 9:
    case 12:
        if (At<unsigned char>(owner, 0x28) != 0u) {
            return;
        }
        flag(enable, 1, name);
        return;
    case 10:
    case 14:
    case 15:
    case 17:
    case 18:
    case 19:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
        if (enable) {
            SetChannelFlag<11, false>(true);
        } else {
            SetChannelFlag<11, false>(false);
            SetChannelFlag<12, true>(true);
        }
        return;
    case 16:
    case 20:
        SetChannelFlag<11, false>(enable);
        SetChannelFlag<12, true>(enable);
        return;
    case 31:
    case 32:
        flag(enable, 5, name);
        return;
    case 33:
        SetChannelFlag<12, false>(enable);
        return;
    case 34:
    case 35:
    case 36:
        if (::nfs::Named<SpeechModuleFn>(&::nfs::audio::Slot_6ff2d0)(1) != nullptr) {
            ::nfs::CodeAt<PurgeSpeechFn>(0x006ff7b0u)(
                ::nfs::Named<SpeechModuleFn>(&::nfs::audio::Slot_6ff2d0)(1));
        }
        flag(enable, 4, name);
        return;
    default:
        flag(enable, 4, name);
        return;
    }
}

}  // namespace

// 0x004C2340: cdecl2, boolean low byte plus borrowed name, void / plain RET.
void AudioSystem::SetFrontEndScreenActive(bool enable, const char* name) {
    if (Global<void*>(NFS_AT(bss_00911FA8)) == nullptr) {
        return;
    }
    const int index = ResolveScreenIndex(name);
    ApplyScreenChannelState(enable, name, index);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c2340, nfs::audio::AudioSystem::SetFrontEndScreenActive);
NFS_DIAGNOSTIC_CODE(0x004c2340, nfs::audio::AudioSystem::SetFrontEndScreenActive);
