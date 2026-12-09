#include <bit>

#include "game/math/precision_arithmetic.h"
#include "game/nis/activity_playback.h"

namespace nfs::nis {
namespace {
void Leave(ActivityPlayback& activity) {
    const auto leave = activity.calls->leave;
    activity.sceneState = 7;
    leave(activity);
}
struct EventCredit {
    ActivityPlayback& activity;
    void* block{};
    unsigned size{};
    bool active{};
    ActivityStep* argument{};
    ~EventCredit() {
        if (active) {
            void* const allocation = argument ? argument->allocationCredit : block;
            active = false;
            activity.calls->release(activity, allocation, size);
        }
    }
    void Post(unsigned bytes, unsigned kind, const char* name = nullptr,
              ActivityStep* step = nullptr) {
        size = bytes;
        block = activity.calls->allocate(activity, bytes);
        if (step) step->allocationCredit = block;
        argument = step;
        active = true;
        if (block) activity.calls->event(activity, block, kind, name);
        active = false;
    }
};
}  // namespace
// 6EA750: retain F32 stores and reload the animation after outgoing callbacks.
void UpdateActivityPlayback(ActivityPlayback& activity, ActivityStep& argument) {
    EventCredit credit{activity};
    if (activity.suppressPlayback != 0) argument.timeWord = 0;
    const unsigned incomingStep = argument.timeWord;
    const math::Calculation step = std::bit_cast<float>(incomingStep);
    const float elapsedBefore = activity.elapsed;
    math::WithPrecision([&]<class Real> {
        activity.elapsed =
            math::StoreCalculation32(math::RoundCalculation<Real>(step + elapsedBefore));
    });
    if (activity.calls->screenFaded(activity)) {
        credit.Post(0xcu, 0);
        credit.Post(0x10u, 1);
    }
    if (activity.loadingScreenPending != 0) {
        activity.loadingScreenPending = 0;
        credit.Post(8u, 2);
    }
    auto* timer = activity.timer;
    if (timer) {
        const float elapsed = timer->elapsed;
        const float limit = timer->limit;
        if (!(elapsed >= limit)) {
            const float time = std::bit_cast<float>(argument.timeWord);
            math::WithPrecision([&]<class Real> {
                timer->elapsed = math::StoreCalculation32(math::RoundCalculation<Real>(
                    math::Calculation(time) + timer->elapsed));
            });
        } else
            Leave(activity);
    } else {
        auto* scene = activity.animation;
        bool playing = false;
        if (scene) {
            volatile float position = static_cast<float>(scene->calls.position(*scene));
            const auto length = scene->calls.length(*scene);
            // 6EA750 reads CAnimScene+28 (elapsed), then +24 (end).
            // ScenePlayback names these same callbacks position and length.
            playing = !(length < position) || activity.iceCount > 0;
        }
        if (playing) {
            const bool paused = activity.animation->playbackState == 1;
            auto* again = activity.animation;
            if (!paused) {
                const unsigned time = argument.timeWord;
                anim::UpdateSceneTime(*again, time);
                anim::UpdateSceneCars(*activity.animation, time);
            } else if (again->playbackState == 1) {
                const unsigned zero = 0;
                anim::UpdateSceneCars(*activity.animation, zero);
            }
        } else {
            const char* name = activity.secondarySceneName;
            if (activity.calls->nameLength(name) > 0) {
                credit.Post(0xcu, 3, name, &argument);
                activity.sceneState = 6;
            } else
                Leave(activity);
        }
    }
    if (activity.iceCount <= 0 && activity.finishEnabled != 0)
        activity.calls->finished(activity);
}
// 6EA960: the elapsed-time gate controls every subsequent publication.
bool SkipActivityPlayback(ActivitySkip& skip) {
    auto& activity = skip.activity;
    if (activity.iceCount > 0) return false;
    if (skip.requiresFlag != 0 && skip.skipEnabled == 0) return false;
    if (activity.sceneState != 5) return false;
    const int kind = skip.kind;
    if (kind == 1 || kind == 2) return false;
    if (skip.limited != 0) {
        if (activity.elapsed > skip.timeLimit) return false;
        skip.skippedEarly = 1;
    }
    void* const playback = skip.playback;
    if (playback) {
        const unsigned clock = skip.clock;
        skip.stop(playback, clock, 1u, 0u);
    }
    activity.sceneState = 7;
    skip.stopMovie();
    void* const module = skip.module(1u);
    if (module) skip.finishModule(module);
    skip.finishCamera();
    auto* scene = activity.animation;
    if (scene) skip.seekEnd(*scene);
    EventCredit credit{activity};
    credit.Post(0xcu, 4);
    return true;
}
}  // namespace nfs::nis
