#include "game/anim/legacy/canimplayer.h"
#include "game/anim/world_scene/entity_tree.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/anim/world_scene/world_animation_event.h"

#include "core/original.h"
#include "game/lua/state/value_stack.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
}
namespace nfs::str { unsigned Hash(const char* text); }

namespace nfs::anim {
namespace {

using RawWord = unsigned __attribute__((may_alias));

volatile RawWord& WordAt(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

using LengthFn = int(const char* text);
using SceneFn = void* NFS_THISCALL(void* player);
using FindFn = void* NFS_THISCALL(void* scene, unsigned hash);

struct Construction {
    WorldAnimationEvent* event;
    volatile unsigned* words;
    volatile bool armed;
};

struct MessageAdmission {
    void* const volatile* message;
    WorldAnimationEvent* volatile event;
    WorldAnimationEvent* result;
    volatile bool armed;
};

struct LuaAdmission {
    ::nfs::lua::ValueStack* volatile state;
    WorldAnimationEvent* volatile event;
    volatile bool armed;
};

bool HasNonnegativeTime(const WorldAnimationEvent* event) {
    unsigned short status;
    auto& time = *reinterpret_cast<volatile float*>(
        reinterpret_cast<unsigned>(event) + 0x0c);
    auto* zero = reinterpret_cast<volatile float*>(
        NFS_AT(sharedFloatZero));
    __asm__("" : "+r"(zero));
    __asm__ volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                     : "=a"(status) : "m"(time), "m"(*zero)
                     : "st", "memory");
    return (status & 0x0100u) == 0;
}

}  // namespace

struct WorldAnimationEventEntries {
    static void CompleteConstruction(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        const char* const name = construction.event->InitializeFields(
            construction.words, construction.armed);
        construction.event->ApplyAnimation(name);
        construction.armed = false;
    }

    static void ResetBaseOnUnwind(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        if (construction.armed) {
            construction.armed = false;
            reinterpret_cast<::nfs::message::QueuedEvent*>(construction.event)
                ->ResetBase();
        }
    }

    static void AdmitMessage(void* payload) {
        auto& admission = *static_cast<MessageAdmission*>(payload);
        admission.event = static_cast<WorldAnimationEvent*>(
            ::nfs::message::EventArena::Allocate(0x20));
        admission.armed = true;
        if (admission.event != nullptr) {
            void* const message = *admission.message;
            volatile unsigned words[4];
            words[3] = WordAt(message, 0x10);
            words[2] = WordAt(message, 0x0c);
            words[1] = WordAt(message, 0x08);
            words[0] = WordAt(message, 0x04);
            admission.result = WorldAnimationEvent::InitializeBorrowed(
                admission.event, words);
        }
        admission.armed = false;
    }

    static void AccountMessageOnUnwind(void* payload) {
        auto& admission = *static_cast<MessageAdmission*>(payload);
        if (admission.armed) {
            admission.armed = false;
            // Native also supplies 0x18; the accepted account boundary ignores it.
            ::nfs::message::EventArena::Account(admission.event);
        }
    }

    static void AdmitLua(void* payload) {
        auto& admission = *static_cast<LuaAdmission*>(payload);
        admission.event = static_cast<WorldAnimationEvent*>(
            ::nfs::message::EventArena::Allocate(0x20));
        admission.armed = true;
        if (admission.event != nullptr) {
            volatile unsigned words[4];
            words[3] = static_cast<unsigned>(
                ::nfs::math::IntegerConversion::ToInt32(admission.state->Number(4)));
            words[2] = static_cast<unsigned>(
                ::nfs::math::IntegerConversion::ToInt32(admission.state->Number(3)));
            volatile float time = admission.state->Number(2);
            words[1] = *reinterpret_cast<volatile RawWord*>(&time);
            words[0] = reinterpret_cast<unsigned>(
                ::nfs::lua::ScalarTextConversion::Text(admission.state, 1));
            WorldAnimationEvent::InitializeBorrowed(admission.event, words);
        }
        admission.armed = false;
    }

    static void AccountLuaOnUnwind(void* payload) {
        auto& admission = *static_cast<LuaAdmission*>(payload);
        if (admission.armed) {
            admission.armed = false;
            ::nfs::message::EventArena::Account(admission.event);
        }
    }
};

WorldAnimationEvent* WorldAnimationEvent::Initialize(
    void* storage, unsigned name, unsigned timeBits, unsigned pause, unsigned stop) {
    volatile unsigned words[4] = {name, timeBits, pause, stop};
    return InitializeBorrowed(storage, words);
}

WorldAnimationEvent* WorldAnimationEvent::InitializeBorrowed(
    void* storage, volatile unsigned* words) {
    auto* event = static_cast<WorldAnimationEvent*>(storage);
    Construction construction{event, words, false};
    ::nfs::platform::RunWithRuntimeCleanup(
        &WorldAnimationEventEntries::CompleteConstruction,
        &WorldAnimationEventEntries::ResetBaseOnUnwind, &construction);
    return event;
}

const char* WorldAnimationEvent::InitializeFields(volatile unsigned* words,
                                                 volatile bool& armed) {
    WordAt(this, 0x04) = 0x20;
    const unsigned time = words[1];
    const unsigned capturedName = words[0];
    const unsigned pause = words[2];
    WordAt(this, 0x0c) = time;
    const unsigned stop = words[3];
    armed = true;
    WordAt(this, 0x00) = NFS_AT(rdata_008A70DC, 0x14);
    WordAt(this, 0x08) = capturedName;
    WordAt(this, 0x10) = pause;
    WordAt(this, 0x14) = stop;
    return reinterpret_cast<const char*>(capturedName);
}

void WorldAnimationEvent::ApplyAnimation(const char* capturedName) {
    if (capturedName == nullptr ||
        ::nfs::CodeAt<LengthFn>(0x00460c50u)(capturedName) == 0) {
        return;
    }
    void* const player = &::nfs::anim::WorldAnimationPlayer();
    if (::nfs::CodeAt<SceneFn>(0x00447380u)(player) == nullptr) {
        return;
    }
    const unsigned hash = ::nfs::str::Hash(
        reinterpret_cast<const char*>(WordAt(this, 0x08)));
    void* const scene = ::nfs::CodeAt<SceneFn>(0x00447380u)(player);
    void* const tree = ::nfs::CodeAt<FindFn>(0x0044b430u)(scene, hash);
    if (tree == nullptr) {
        return;
    }
    if (HasNonnegativeTime(this)) {
        static_cast<CWorldAnimEntityTree*>(tree)->SetTime(WordAt(this, 0x0c));
    }
    if (WordAt(this, 0x14) != 0) {
        static_cast<CWorldAnimEntityTree*>(tree)->Stop();
    } else if (WordAt(this, 0x10) != 0) {
        static_cast<CWorldAnimEntityTree*>(tree)->Pause();
    } else {
        static_cast<CWorldAnimEntityTree*>(tree)->Play();
    }
}

WorldAnimationEvent* WorldAnimationEvent::FromMessage(void* const volatile& message) {
    MessageAdmission admission{&message, nullptr,
        reinterpret_cast<WorldAnimationEvent*>(0x20u), false};
    ::nfs::platform::RunWithRuntimeCleanup(
        &WorldAnimationEventEntries::AdmitMessage,
        &WorldAnimationEventEntries::AccountMessageOnUnwind, &admission);
    return admission.result;
}

int WorldAnimationEvent::FromLua(::nfs::lua::ValueStack* state) {
    LuaAdmission admission{state, nullptr, false};
    if (::nfs::lua::ValueStack::Count(admission.state) != 4) {
        return 0;
    }
    ::nfs::platform::RunWithRuntimeCleanup(
        &WorldAnimationEventEntries::AdmitLua,
        &WorldAnimationEventEntries::AccountLuaOnUnwind, &admission);
    return 0;
}

}  // namespace nfs::anim
