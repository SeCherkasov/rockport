#include "game/message/sequencer/sequencer_timing.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>

namespace nfs::message {
namespace {
void DeliverTimed(SequencerPlayback& state, float from, float to, SequencerDelivery& owner) {
    const TimedSpan& original = *state.span;
    if (!original.count) return;
    const float* times = original.times;
    auto first = std::lower_bound(times, times + original.count, from);
    unsigned index = static_cast<unsigned>(first - times);
    if (index == original.count) return;
    if (*first == from) ++index;
    while (index < state.span->count && times[index] <= to) {
        if (owner.Accept(state)) owner.Fire(state.span->lists[index]);
        ++index;
    }
}
}

bool AdvanceSequencer(SequencerPlayback& state, unsigned token, unsigned timeBits, SequencerDelivery& owner) {
    const float point = std::bit_cast<float>(timeBits);
    if (!(state.currentTime < point) || state.resumeTime >= 0) return false;
    const float previous = state.progress;
    state.progress = state.currentTime < 0 ? 0 : math::WithPrecision([&]<class Real>() {
        const auto dt = math::RoundCalculation<Real>(double(point) - state.currentTime);
        const auto change = math::RoundCalculation<Real>(dt * state.rate);
        return math::StoreCalculation32(math::RoundCalculation<Real>(change + state.progress));
    });
    DeliverTimed(state, previous, state.progress, owner);
    const float end = state.span->endTime;
    if (end >= 0 && state.progress >= end) return owner.Terminate(state, token, timeBits);
    state.currentTime = point;
    return false;
}

float ResumedSequencerTime(float elapsed, float countdown, float current) {
    return math::WithPrecision([&]<class Real>() {
        const auto delta = math::RoundCalculation<Real>(math::Calculation(elapsed) - countdown);
        return math::StoreCalculation32(math::RoundCalculation<Real>(delta + current));
    });
}

bool FinishSequencerResume(SequencerPlayback& state, float elapsed, unsigned value, SequencerDelivery& owner) {
    const float countdown = state.resumeTime;
    if (!(countdown >= 0)) return false;
    state.resumeTime = -1;
    state.currentTime = ResumedSequencerTime(elapsed, countdown, state.currentTime);
    return owner.Resumed(state, value);
}
}
