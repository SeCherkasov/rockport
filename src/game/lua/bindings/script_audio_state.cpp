#include "game/audio/nis/sound_channel_flags.h"
#include "game/lua/bindings/script_audio_state.h"
#include "game/message/events/arena.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"

#include <cstddef>
#include <span>

namespace nfs::audio {
void* NFS_THISCALL Construct_6253d0(void*, void*, unsigned);
bool IsPlaying_6ff2f0(int);
}

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) StateBinding {
    const char* volatile name;
    volatile unsigned state;
};
static_assert(sizeof(StateBinding) == 8);
static_assert(offsetof(StateBinding, state) == 4);
constexpr std::size_t kAudioStateCount = 9;

// Native 0x006048FC starts at the first state field and walks nine
// eight-byte rows. Keep the separate volatile reads around event allocation.
constinit StateBinding audioStateBindings[kAudioStateCount] = {
    {"eNIS_Start", 2},
    {"eNIS_321GO", 3},
    {"eNIS_Busted", 4},
    {"eNIS_EndofRace", 5},
    {"eFE_PostRaceScreen", 6},
    {"eFE_CameraScreen", 7},
    {"eLOAD_GeneralLoading", 10},
    {"eLOAD_BustedLoading", 11},
    {"eMAX_GameFlowStates", 15},
};

std::span<StateBinding, kAudioStateCount> StateBindings() {
    return audioStateBindings;
}
} // namespace

struct ScriptAudioState::PendingStateEvent {
    StateBinding* row;
    unsigned value;
    void* volatile allocation;
    unsigned soundState;
    volatile bool armed;
};

void ScriptAudioState::ConstructEvent(void* payload) {
    auto& pending = *static_cast<PendingStateEvent*>(payload);
    void* const allocation = message::EventArena::Allocate(16);
    pending.allocation = allocation;
    pending.armed = true;
    if (allocation != nullptr) {
        const unsigned eventState = pending.row->state;
        audio::Construct_6253d0(allocation, reinterpret_cast<void*>(eventState),
                               pending.value);
    }
    // Native 60493F reads again, including on the null-allocation path, while
    // the allocation credit is still armed. It does not reuse eventState.
    pending.soundState = pending.row->state;
    pending.armed = false;
}

void ScriptAudioState::CancelEvent(void* payload) {
    auto& pending = *static_cast<PendingStateEvent*>(payload);
    if (pending.armed) {
        pending.armed = false;
        message::EventArena::Account(pending.allocation);
    }
}

void ScriptAudioState::ApplySoundState(unsigned state, unsigned value) {
    int channel;
    const char* label;
    switch (state) {
    case 0:
        channel = 16;
        label = "LuaCall:error";
        break;
    case 5:
        channel = 7;
        label = "LuaCall:end of race";
        break;
    case 7:
    case 8:
        channel = 1;
        label = "LuaCall:fe cam";
        break;
    case 10:
        channel = 0;
        label = "LuaCall:loading";
        break;
    case 11:
        channel = 14;
        label = "LuaCall:bust load";
        break;
    case 13:
        channel = 5;
        label = "LuaCall:sms";
        break;
    case 14:
        channel = 3;
        label = "LuaCall:raceover";
        break;
    default:
        return;
    }
    audio::SoundChannelFlags::Apply(static_cast<unsigned char>(value), channel, label);
}

void ScriptAudioState::SetFlagIncoming(const char* const volatile* name,
                                       unsigned value) {
    for (auto& binding : StateBindings()) {
        StateBinding* const row = &binding;
        const char* const expected = row->name;
        const char* const currentName = *name;
        if (str::Compare(currentName, expected) != 0) continue;
        PendingStateEvent event{row, value, nullptr, 0, false};
        platform::RunWithRuntimeCleanup(ConstructEvent, CancelEvent, &event);
        ApplySoundState(event.soundState, value);
    }
}

bool ScriptAudioState::IsCopSpeechPlaying() {
    return audio::IsPlaying_6ff2f0(1);
}
} // namespace nfs::lua
