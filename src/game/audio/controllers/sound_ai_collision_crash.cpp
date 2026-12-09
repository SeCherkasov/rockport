#if defined(__i386__)
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/controllers/sound_ai_collision_detail.h"
#include "game/audio/legacy/soundai.h"

namespace nfs::audio {
using namespace sound_ai_collision_detail;

void SoundAICollisionController::HandleCrash(void* event, const Parties& parties) {
    unsigned char* const at = speech_;
    auto* const sound = reinterpret_cast<SoundAI*>(at - 0x48);
    const auto able = parties.able;
    const auto mineA = parties.mineA;
    const auto mineB = parties.mineB;
    const auto nodeA = parties.nodeA;
    // 0x0071BBB4..0x0071BDDE.
    const float level = CollisionSpeedShare(at, event);
    void* const face = ::nfs::Named<InterfaceLookupFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(nodeA, 0x4), CodeAddress(0x004040e0u));
    if (face == nullptr) {
        return;
    }
    const int what = Slot<IntegerFn>(face, 0x58)(face);
    if (what == 2) {
        // 0x0071BC8F..0x0071BD31.
        void* const mine = mineA != nullptr ? mineA : mineB;
        if (mine == nullptr) {
            return;
        }
        if (static_cast<short>(able) <= 0) {
            return;
        }
        if (!Slot<PredicateFn>(mine, 0x60)(mine)) {
            return;
        }
        if (level >= At<float>(At<void*>(at, 0x13c), 0x48)) {
            void* const talk = At<void*>(at, 0x1bc);
            if (talk != nullptr && At<unsigned char>(talk, 0x58) != 0) {
                Slot<ActionFn>(mine, 0x114)(mine);
            } else {
                Slot<ActionFn>(mine, 0x104)(mine);
            }
        }
        if (Slot<PredicateFn>(mine, 0x1ac)(mine) &&
            static_cast<unsigned>(sound->VoiceWordCount()) > 1u) {
            ::nfs::Named<NotifyActorsFn>(&::nfs::sweep28::NotifyOthers_708470)(sound, mine);
        }
        const int id = Slot<IntegerFn>(mine, 0x30)(mine);
        ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(
            At<void*>(at, 0x1bc), 4, id, level);
        return;
    }
    if (what != 0) {
        return;
    }
    // 0x0071BD36..0x0071BDDE.
    volatile float closing =
        ::nfs::Named<::nfs::math::LengthOf_410180Fn>(&::nfs::math::LengthOf_410180)(
            &At<float>(event, 0x50));
    void* const body = Slot<ObjectFn>(nodeA, 0x54)(nodeA);
    const long double top = Slot<WideValueFn>(body, 0x2c)(body);
    const float by = closing;
    long double ratio;
    if (by > Global<const float>(NFS_AT(sharedFloatZero))) {
        ratio = top / by;
    } else {
        ratio = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }
    const long double limit =
        static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) -
        At<float>(At<void*>(at, 0x13c), 0x98);
    if (!(ratio < limit)) {
        return;
    }
    At<unsigned>(at, 0x1d8) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    if (At<int>(at, 0x18c) != 0) {
        return;
    }
    if (At<int>(at, 0xf0) != 2) {
        return;
    }
    void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(sound, 0, 1);
    if (cop == nullptr) {
        return;
    }
    const int id = Slot<IntegerFn>(cop, 0x30)(cop);
    ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(
        At<void*>(at, 0x1bc), 5, id, level);
    return;
}

}  // namespace nfs::audio

#endif
