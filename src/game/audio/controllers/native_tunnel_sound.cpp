#include <bit>
#include <cmath>

#include "game/audio/controllers/tunnel_sound_native.h"
#include "game/audio/legacy/hundredthsdb.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::audio {
namespace {
using math::Calculation;
template <class Real>
Calculation R(Calculation value) {
    return math::RoundCalculation<Real>(value);
}
float F(Calculation value) { return math::StoreCalculation32(value); }
float Quiet(float value) {
    volatile Calculation loaded = value;
    return F(loaded);
}
unsigned Word(const float& value) { return std::bit_cast<unsigned>(value); }
Calculation Select(Calculation answer, float loaded, float memory) {
    const unsigned a = Word(loaded), b = Word(memory);
    if ((a & 0x7fffffffu) <= 0x7f800000u || (b & 0x7fffffffu) <= 0x7f800000u)
        return answer;
    return std::bit_cast<float>(math::SelectLoadedFloatNaN(a, b, Word(F(answer))));
}
Calculation SelectWide(Calculation answer, Calculation first, Calculation second) {
    if (!std::isnan(first) || !std::isnan(second)) return answer;
    return Select(answer, F(first), F(second));
}
void Copy(float& to, const float& from) { __builtin_memcpy(&to, &from, 4); }
int Add(int a, int b) { return int(unsigned(a) + unsigned(b)); }
int Floor(int value) { return value <= -10000 ? -10000 : value > 0 ? 0 : value; }
int ClampWord(int value) { return value <= 0 ? 0 : value > 0x7fff ? 0x7fff : value; }
template <class Real>
Calculation Speed(VehicleSignalSource* owner) {
    const float* v = owner->body->velocity;
    const Calculation z = v[2], y = v[1], x = v[0];
    const Calculation xx = R<Real>(x * x), yy = R<Real>(y * y), zz = R<Real>(z * z);
    const Calculation xy = SelectWide(R<Real>(xx + yy), xx, yy);
    const Calculation sum = SelectWide(R<Real>(xy + zz), xy, zz);
    return R<Real>(nfs::SquareRoot(sum));
}
void Regenerate(RangeCurve& curve, Calculation speed) {
    curve.input = F(speed);
    // PublishClampedInterpolation (4B0720) calls Recalculate unconditionally.
    curve.Recalculate();
}
void Post(TunnelSoundEnvironment& environment, NativeDriveByEvent& event) {
    void* recipient = environment.services.Post(event);
    if (recipient != nullptr) environment.services.Deliver(recipient, event);
}
template <class Real>
Calculation Approach(float standing, float wanted, float step) {
    const Calculation above = R<Real>(Calculation(standing) + step);
    if (Calculation(wanted) > above) return above;
    const Calculation below = R<Real>(Calculation(standing) - step);
    return Calculation(wanted) < below ? below : Calculation(wanted);
}
}  // namespace
void NativeTunnelSoundController::RefreshSource() {
    auto* held = owner;
    inTunnel = 0;
    publishedInTunnel = 0;
    announceTransition = held->body->mode == 0 && held->key == 0 ? 1 : 0;
    occluded = 0;
}
NativeTunnelZone* NativeTunnelSoundController::FindTunnel(const float* point, int row) {
    auto& services = environment.services;
    auto* entry = services.FindZone(point, row, nullptr);
    while (entry != nullptr) {
        if (entry->height == 0) return entry;
        if (entry->height >= owner->body->position[2]) return entry;
        entry = services.FindZone(point, row, entry);
    }
    return nullptr;
}
void NativeTunnelSoundController::PublishMixerOutputs() {
    output[0] = 0;
    output[1] = 0;
    output[2] = 0;
    output[3] = 0;
    output[4] = occluded ? 0x7fff : 0;
    if (owner->body->mode == 0) {
        output[5] = scaledLevels[3];
        output[6] = scaledLevels[2];
    }
    if (!inTunnel) return;
    output[TunnelKindOutputChannel(tunnelKind)] = 0x7fff;
    output[3] = 0x7fff;
}
void NativeTunnelSoundController::SetReverbShift(int shift) {
    if (transitionRequested || transitionPending) return;
    const unsigned index = reverbType;
    reverbShift = F(Calculation(shift));
    const auto& row = environment.presets[index];
    targetLevels[0] = F(GainFromHundredthsDb_4e4270(Floor(Add(row.firstLevel, shift))));
    targetLevels[1] = F(GainFromHundredthsDb_4e4270(Floor(Add(row.secondLevel, shift))));
}
void NativeTunnelSoundController::RequestReverb(unsigned type, int shift) {
    requestedReverbType = type;
    reverbShift = F(Calculation(shift));
    transitionRequested = 1;
    const int duration = environment.presets[unsigned(reverbType)].requestDuration;
    const Calculation rate = math::WithPrecision([&]<class Real> {
        return math::IntegerFloatProduct<Real>(duration, environment.millisecondsScale);
    });
    transition.duration = F(rate);
    if (rate <= 0) transition.duration = std::bit_cast<float>(0x3c23d70au);
    transition.to = 1;
    transition.from = 0;
    transition.shape = 0;
    transition.complete = 0;
    transition.value = 0;
    transition.elapsed = 0;
    targetLevels[0] = 0;
    targetLevels[1] = 0;
    targetLevels[2] = 1;
    targetLevels[3] = 1;
}
void NativeTunnelSoundController::UpdateReverb() {
    auto& e = environment;
    previousReverbIndex = reverbIndex;
    unsigned kept = 0;
    if (e.services.HasReverbAccessor()) {
        auto* held = car;
        if (held != nullptr && sourceKind == 2 && held->body != nullptr) {
            const float* p = held->body->position;
            e.services.CaptureReverb(Word(p[0]), Word(p[1]));
            reverbIndex = int(e.services.ReverbWord(0));
            kept = e.services.ReverbWord(2);
        }
    }
    if (reverbIndex >= 12 || reverbIndex < 0) reverbIndex = e.worldMode != 1 ? 9 : 0;
    const int index = reverbIndex;
    int type = e.reverbMapping[index];
    if (type >= 12) type = 9;
    if (index != previousReverbIndex && !inTunnel)
        RequestReverb(unsigned(type), int(kept));
    else
        SetReverbShift(int(kept));
}
void NativeTunnelSoundController::UpdateTunnelState() {
    bool blocked = false;
    for (int kind : {3, 4, 5, 7, 10}) {
        tunnelKind = kind;
        auto* last = FindTunnel(owner->body->position, kind);
        blocked = last != nullptr && (kind != 10 || last->flags != 1);
        if (blocked) break;
    }
    if (!blocked) {
        tunnelKind = 0;
        if (inTunnel) {
            inTunnel = 0;
            if (owner->body->mode == 0) {
                environment.services.Announce(0);
                int level = environment.reverbMapping[reverbIndex];
                if (level >= 12) level = 9;
                RequestReverb(unsigned(level), 0);
            }
        }
    } else if (!inTunnel) {
        inTunnel = 1;
        if (owner->body->mode == 0) {
            environment.services.Announce(1);
            const int kind = tunnelKind;
            RequestReverb(kind == 3 ? 5 : kind < 3 || kind > 5 ? 3 : 6, 0);
        }
    }
    publishedInTunnel = inTunnel;
    if (owner->body->mode == 0) environment.currentTunnelKind = unsigned(tunnelKind);
}
void NativeTunnelSoundController::UpdateDriveBy(float step) {
    math::WithPrecision([&]<class Real> {
        const Calculation first = R<Real>(Calculation(approachCooldown) - step);
        approachEvent = 0;
        exitEvent = 0;
        approachCooldown = F(first);
        if (first < 0) approachCooldown = 0;
        const Calculation second = R<Real>(Calculation(exitCooldown) - step);
        exitCooldown = F(second);
        if (second < 0) exitCooldown = 0;
        driveByKind = 0;
        auto* heldBody = car->body;
        const float* heading = heldBody->heading;
        float planar[2] = {heading[0], Quiet(heading[1])};
        float unit[2];
        math::NormalisePlanar(unit, planar);
        const Calculation reach =
            R<Real>(Calculation(car->body->extent) * environment.probeScale);
        const float aheadX =
            F(SelectWide(R<Real>(Calculation(unit[0]) * reach), unit[0], reach));
        const float aheadY =
            F(SelectWide(R<Real>(Calculation(unit[1]) * reach), unit[1], reach));
        float probe[3];
        probe[0] = F(Select(R<Real>(Calculation(aheadX) + heldBody->position[0]), aheadX,
                            heldBody->position[0]));
        probe[1] = F(Select(R<Real>(Calculation(aheadY) + heldBody->position[1]), aheadY,
                            heldBody->position[1]));
        probe[2] = Quiet(owner->body->position[2]);
        NativeTunnelZone* type = nullptr;
        for (int kind : {3, 4, 5}) {
            driveByKind = kind;
            type = FindTunnel(probe, kind);
            if (type != nullptr) break;
        }
        if (type == nullptr) driveByKind = 0;
        auto& curve = environment.speedCurve;
        if (!inTunnel) {
            if (driveByKind && (approachCooldown < 0.01f || approachZone != type)) {
                Regenerate(curve, Speed<Real>(car));
                if (curve.value > 0.01f) {
                    approachEvent = 1;
                    approachZone = type;
                    approachCooldown = 3;
                    Copy(eventPosition[0], probe[0]);
                    Copy(eventPosition[1], probe[1]);
                    eventPosition[2] =
                        F(R<Real>(Calculation(car->body->position[2]) + 10));
                    Regenerate(curve, Speed<Real>(car));
                    Copy(approachGain, curve.value);
                    NativeDriveByEvent event;
                    event.source = car;
                    event.kind = 4;
                    event.speed = F(Speed<Real>(owner));
                    event.type = approachZone;
                    event.place[1] = Word(eventPosition[1]);
                    event.place[2] = Word(eventPosition[2]);
                    event.place[0] = Word(eventPosition[0]);
                    Post(environment, event);
                }
            }
            if (!inTunnel) return;
        }
        if (driveByKind != 0 || tunnelKind != 3) return;
        if (!(exitCooldown < 0.01f) && exitZone == type) return;
        Regenerate(curve, Speed<Real>(car));
        if (!(curve.value > 0.01f)) return;
        exitEvent = 1;
        exitCooldown = 3;
        exitZone = type;
        Copy(eventPosition[0], probe[0]);
        Copy(eventPosition[1], probe[1]);
        eventPosition[2] = F(R<Real>(Calculation(car->body->position[2]) + 10));
        Regenerate(curve, Speed<Real>(car));
        Copy(exitGain, curve.value);
        NativeDriveByEvent event;
        event.kind = 5;
        event.source = car;
        event.speed = F(Speed<Real>(owner));
        event.place[1] = Word(eventPosition[1]);
        event.place[2] = Word(eventPosition[2]);
        event.type = nullptr;
        event.place[0] = Word(eventPosition[0]);
        Post(environment, event);
    });
}
void NativeTunnelSoundController::UpdateReflection(unsigned stepWord) {
    transitionEvent = 0;
    transition.Advance(stepWord);
    auto& e = environment;
    if (transitionRequested) {
        if (transition.complete && !wasInterpolating) {
            if (announceTransition) transitionEvent = 1;
            const int index = int(requestedReverbType);
            transitionPending = 1;
            transitionRequested = 0;
            reverbType = index;
            transition.Initialize(0, 0x3f800000,
                                  e.presets[unsigned(index)].reflectionDuration, 0);
            const float pending = reverbShift;
            Copy(currentLevels[0], targetLevels[0]);
            Copy(currentLevels[3], targetLevels[3]);
            Copy(currentLevels[1], targetLevels[2]);
            Copy(currentLevels[2], targetLevels[1]);
            const int shift = math::IntegerConversion::ToInt32FromFloat(pending);
            const auto& held = e.presets[unsigned(reverbType)];
            targetLevels[0] =
                F(GainFromHundredthsDb_4e4270(Floor(Add(held.firstLevel, shift))));
            targetLevels[1] =
                F(GainFromHundredthsDb_4e4270(Floor(Add(held.secondLevel, shift))));
            targetLevels[2] = F(GainFromHundredthsDb_4e4270(
                e.presets[unsigned(reverbType)].firstUnshiftedLevel));
            targetLevels[3] = F(GainFromHundredthsDb_4e4270(
                e.presets[unsigned(reverbType)].secondUnshiftedLevel));
        }
    } else if (transitionPending && transition.complete) {
        Copy(currentLevels[0], targetLevels[0]);
        transitionPending = 0;
        Copy(currentLevels[1], targetLevels[2]);
        Copy(currentLevels[2], targetLevels[1]);
        Copy(currentLevels[3], targetLevels[3]);
    }
    math::WithPrecision([&]<class Real> {
        Calculation values[4];
        if (!transitionRequested && !transitionPending) {
            const float step = e.approachStep;
            for (unsigned i = 0; i < 4; ++i) {
                const unsigned slot = i == 1 ? 2 : i == 2 ? 1 : i;
                values[i] = Approach<Real>(currentLevels[i], targetLevels[slot], step);
                currentLevels[i] = F(values[i]);
            }
            const Calculation scale = e.mixerScale;
            for (unsigned i = 0; i < 4; ++i)
                scaledLevels[i] =
                    math::IntegerConversion::ToInt32(R<Real>(values[i] * scale));
        } else {
            const Calculation share = transition.value, scale = e.mixerScale;
            for (unsigned i = 0; i < 4; ++i) {
                const unsigned slot = i == 1 ? 2 : i == 2 ? 1 : i;
                const Calculation delta =
                    R<Real>(Calculation(targetLevels[slot]) - currentLevels[i]);
                const Calculation value =
                    R<Real>(R<Real>(delta * share) + currentLevels[i]);
                scaledLevels[i] =
                    math::IntegerConversion::ToInt32(R<Real>(value * scale));
            }
        }
    });
    if (ditherPhase) {
        scaledLevels[2] = ClampWord(Add(scaledLevels[2], 1));
        scaledLevels[0] = ClampWord(Add(scaledLevels[0], 1));
        ditherPhase = 0;
    } else
        ditherPhase = 1;
    wasInterpolating = transition.complete == 0 ? 1 : 0;
}
void NativeTunnelSoundController::UpdateOcclusion(float elapsed) {
    auto& e = environment;
    if (e.listenerCount > 1) return;
    math::WithPrecision([&]<class Real> {
        const Calculation remaining = R<Real>(Calculation(occlusionTimer) - elapsed);
        occlusionTimer = F(remaining);
        if (remaining > 0) return;
        const float reset = e.occlusionReset;
        Copy(occlusionTimer, reset);
        const int mine = tunnelKind, current = int(e.currentTunnelKind);
        if (mine == current || (current != 3 && mine != 3)) {
            occluded = 0;
            return;
        }
        float segment[8];
        segment[0] = -Quiet(e.listenerPosition[1]);
        const float* position = owner->body->position;
        Copy(segment[2], e.listenerPosition[0]);
        Copy(segment[1], e.listenerPosition[2]);
        Copy(segment[6], position[0]);
        segment[4] = -Quiet(position[1]);
        Copy(segment[5], position[2]);
        const Calculation measured =
            math::geometry::Distance3DRaw(segment, segment + 4, true);
        float reach = F(measured);
        if (measured > e.occlusionLimit) reach = e.occlusionLimit;
        segment[1] = F(R<Real>(Calculation(segment[1]) + 2));
        // Original normalizes an otherwise dead four-word manager scratch
        // (including two unwritten stack words), then replaces its filter/mode
        // with 0/3. CheckWorldSegment consumes the resulting filter and XYZ
        // endpoints, never the scratch direction or endpoint W cells.
        world::CollisionContact answer;
        if (!world::CheckWorldSegment(e.world, 0, segment, answer, 2)) {
            occluded = 0;
            return;
        }
        float hit[3];
        __builtin_memcpy(hit, answer.point.data(), 12);
        const Calculation reached = math::geometry::SquaredDistance(segment, hit);
        const Calculation span = R<Real>(R<Real>(Calculation(reach) * reach) - 9);
        occluded = span > reached ? 1 : 0;
    });
}
void NativeTunnelSoundController::Update(const volatile unsigned& stepWord) {
    if (environment.services.HasManager()) environment.services.FindSource(owner->key);
    const unsigned argument = stepWord;
    UpdateTunnelState();
    UpdateDriveBy(std::bit_cast<float>(argument));
    UpdateReverb();
    UpdateReflection(argument);
    const int mode = owner->body->mode;
    if (mode == 1 || mode == 2) UpdateOcclusion(std::bit_cast<float>(argument));
}
}  // namespace nfs::audio
