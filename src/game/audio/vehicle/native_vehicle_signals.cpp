#include <bit>

#include "game/audio/vehicle/vehicle_signal_native.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"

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
int Clamp(int value, int low, int high) {
    return value < low ? low : value > high ? high : value;
}
void Copy(float& to, const float& from) { __builtin_memcpy(&to, &from, 4); }
struct VoiceCredit {
    VehicleSignalEnvironment& environment;
    SignalVoiceKind kind;
    VehicleEffectVoice* value;
    bool armed{true};
    ~VoiceCredit() {
        if (armed) environment.services.Abandon(kind, value);
    }
};
void Build(VehicleSignalEnvironment& e, SignalVoiceKind kind, VehicleEffectVoice& node,
           int level) {
    int* p = node.parameters;
    p[0] = level;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0x61a8;
    p[6] = 0;
    p[7] = 0x7fff;
    p[8] = 0;
    if (e.services.Build(kind, node) < 0) {
        e.services.Fallback(kind);
        e.services.Build(kind, node);
    }
}
template <class Real>
Calculation Reach(const float* source, const float* point) {
    const Calculation x = R<Real>(Calculation(source[0]) - point[0]);
    const Calculation y = R<Real>(Calculation(source[1]) - point[1]);
    const Calculation z = R<Real>(Calculation(source[2]) - point[2]);
    const Calculation sum =
        R<Real>(R<Real>(R<Real>(z * z) + R<Real>(y * y)) + R<Real>(x * x));
    return R<Real>(nfs::SquareRoot(sum));
}
}  // namespace
// 4BA050: only the two leading entries participate; the second root is
// compared wide but its selected result has already passed through FST32.
Calculation NearestSignalListenerDistance(const VehicleSignalEnvironment& e,
                                          const float* point) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const float* first = e.leadingPosition;
        Calculation best = 100000;
        if (first != nullptr) {
            const Calculation reached = Reach<Real>(first, point);
            best = reached < 100000 ? reached : 100000;
        }
        const float* second = e.secondPosition;
        if (second == nullptr) return best;
        const Calculation reached = Reach<Real>(second, point);
        const float stored = F(reached);
        return reached < best ? Calculation(stored) : best;
    });
}
void NativeSirenSound::ReleaseVoice() {
    auto* held = voice;
    if (held != nullptr) environment.services.Release(SignalVoiceKind::Siren, held);
    voice = nullptr;
}
void NativeSirenSound::InitializeSfx() {
    auto& e = environment;
    if (e.masterMask == 0) return;
    unsigned* packed = packedParameters;
    if (packed != nullptr) packed[15] = 1;
    lowSpeed = car->body->loudness < 0.01f ? 1 : 0;
    currentState = -1;
    previousState = -1;
    timer = math::WithPrecision([&]<class Real> {
        return F(R<Real>(math::RandomScaledFrom_45d9e0(2, &e.randomState) + 6));
    });
}
void NativeSirenSound::UpdateActivation() {
    auto* body = car->body;
    if (body == nullptr) return;
    const int marker = body->sirenMarker;
    if (marker == -1)
        enabled = 0;
    else if (currentState != 3)
        enabled = 1;
    else {
        const int delta = int(environment.ticks - stamp);
        const Calculation elapsed = math::WithPrecision([&]<class Real> {
            return math::IntegerFloatProduct<Real>(delta, environment.tickScale);
        });
        enabled = elapsed > 10 ? 0 : 1;
    }
    const unsigned char held = enabled;
    if (marker == -1) {
        if (held != 0) enabled = 0;
    } else if (held == 0)
        enabled = 1;
}
int NativeSirenSound::StepTimer(unsigned stepWord) {
    return math::WithPrecision([&]<class Real> {
        const Calculation remaining =
            R<Real>(Calculation(timer) - std::bit_cast<float>(stepWord));
        timer = F(remaining);
        // TEST AH,5 / SETNP: only an ordered negative result expires.
        if (!(remaining < 0) && car->body->sirenMarker != 2) return currentState;
        timer = F(math::RandomScaledFrom_45d9e0(3, &environment.randomState));
        return int(car->body->sirenMarker);
    });
}
void NativeSirenSound::AdvanceState() {
    const int previous = currentState;
    auto* owner = car;
    previousState = previous;
    const unsigned step = owner->stepWord;
    const int answer = StepTimer(step);
    currentState = answer;
    int published = 0;
    switch (unsigned(answer) + 1) {
        case 0:
            enabled = 0;
            break;
        case 1:
        case 2:
        case 3:
            published = answer;
            stamp = environment.ticks;
            break;
        case 4:
            published = answer;
            if (previousState != 3) stamp = environment.ticks;
            break;
        default:
            break;
    }
    voice->parameters[4] = Clamp(published, 0, 7);
    auto* node = voice;
    if (node->inner != nullptr)
        environment.services.Submit(SignalVoiceKind::Siren, *node);
}
void NativeSirenSound::PublishParameters(VehicleEffectVoice* held) {
    auto& e = environment;
    const unsigned* packed = packedParameters;
    held->parameters[0] = packed ? int((packed[0] >> 16) & 0x7fff) : 0;
    packed = packedParameters;
    int pitch = 0;
    if (packed) {
        const bool open = e.services.GateOpen();
        const unsigned raw = *static_cast<const volatile unsigned*>(packed);
        if (open) pitch = int(raw & 0xffff);
    }
    voice->parameters[2] = Clamp(pitch, 0, 0xffff);
    packed = packedParameters;
    const int scaled = packed ? PitchMultiplier((packed[1] >> 16) & 0xffff, e.pitch) : 0;
    const int offset = int(unsigned(scaled) - 0x1000u);
    voice->parameters[1] = Clamp(offset, -0x4000, 0x4000);
    const Calculation reached = NearestSignalListenerDistance(e, car->body->position);
    const int far = math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(
            R<Real>(R<Real>(reached * e.distanceScale) * 1024));
    });
    packed = packedParameters;
    const int spread = packed ? int(packed[2] & 0x7fff) : 0;
    voice->parameters[8] = spread;
    voice->parameters[3] = Clamp(far, 0, 0x400);
}
void NativeSirenSound::Process() {
    auto& e = environment;
    if (enabled == 0) {
        levels[5] = 0;
        if (voice != nullptr) ReleaseVoice();
        return;
    }
    levels[5] = 0x7fff;
    if (voice == nullptr) {
        e.services.Name(SignalVoiceKind::Siren, this);
        auto* node = e.services.Allocate(SignalVoiceKind::Siren);
        VoiceCredit credit{e, SignalVoiceKind::Siren, node};
        if (node != nullptr) Build(e, SignalVoiceKind::Siren, *node, 0);
        credit.armed = false;
        voice = node;
    }
    auto* initial = voice;
    if (initial == nullptr) return;
    PublishParameters(initial);
    AdvanceState();
}
void NativeTrafficHornSound::ReleaseVoice() {
    auto* node = voice;
    if (node != nullptr) environment.services.Release(SignalVoiceKind::TrafficHorn, node);
    auto* owner = car;
    voice = nullptr;
    forced = 0;
    active = 0;
    const float clock = owner->clock;
    fading = 0;
    Copy(restedAt, clock);
}
void NativeTrafficHornSound::EndHonk() {
    fading = 1;
    fade.Initialize(0x3f800000, 0, 150, 0);
}
void NativeTrafficHornSound::FadeIfForced() {
    if (forced && !fading) EndHonk();
}
void NativeTrafficHornSound::BeginHonk(const volatile unsigned& levelWord) {
    auto& e = environment;
    if (voice != nullptr) e.services.Release(SignalVoiceKind::TrafficHorn, voice);
    voice = nullptr;
    e.services.Name(SignalVoiceKind::TrafficHorn, this);
    auto* node = e.services.Allocate(SignalVoiceKind::TrafficHorn);
    VoiceCredit credit{e, SignalVoiceKind::TrafficHorn, node};
    if (node != nullptr)
        Build(e, SignalVoiceKind::TrafficHorn, *node, Clamp(int(levelWord), 0, 50));
    auto* firstCar = car;
    voice = node;
    e.lastHornStart = firstCar->clock;
    const float started = car->clock;
    credit.armed = false;
    Copy(startedAt, started);
    fade.Initialize(0x3f800000, 0x3f800000, 1, 0);
    fading = 0;
}
unsigned char NativeTrafficHornSound::Notices(int index) {
    return math::WithPrecision([&]<class Real>() -> unsigned char {
        const auto* listener = environment.listeners[index];
        const float* position = listener->body->position;
        const float* own = car->body->position;
        float flat[3];
        flat[0] = F(R<Real>(Calculation(position[0]) - own[0]));
        flat[1] = F(R<Real>(Calculation(position[1]) - own[1]));
        const Calculation vertical = R<Real>(Calculation(position[2]) - own[2]);
        const Calculation sum = R<Real>(R<Real>(R<Real>(Calculation(flat[1]) * flat[1]) +
                                                R<Real>(Calculation(flat[0]) * flat[0])) +
                                        R<Real>(vertical * vertical));
        const Calculation wideReach = R<Real>(nfs::SquareRoot(sum));
        const float reach = F(wideReach);
        if (wideReach > environment.noticeRange) return 0;
        if (reach < 3) return 1;
        flat[2] = 0;
        float unit[3];
        math::NormaliseThree(unit, flat);
        __builtin_memcpy(flat, unit, 12);
        const float* heading = car->body->heading;
        float facing[3] = {heading[0], Quiet(heading[1]), 0};
        math::NormaliseThree(unit, facing);
        const Calculation xy = R<Real>(R<Real>(Calculation(unit[1]) * flat[1]) +
                                       R<Real>(Calculation(unit[0]) * flat[0]));
        const unsigned char mode = environment.raceMode;
        const float along = F(R<Real>(xy + R<Real>(Calculation(unit[2]) * flat[2])));
        if (mode != 0 || environment.alternateMode != 0) {
            const Calculation cone =
                math::SineOfRadians(std::bit_cast<float>(0x4064fcb9u));
            return cone > along ? 0 : 1;
        }
        const Calculation ahead = math::SineOfRadians(std::bit_cast<float>(0x4011361eu));
        if (ahead < along) return 1;
        const Calculation behind = math::SineOfRadians(std::bit_cast<float>(0x4011361eu));
        return -behind > along && reach < 10 ? 1 : 0;
    });
}
void NativeTrafficHornSound::UpdateState(const volatile unsigned& stepWord) {
    if (car->active == 0) return;
    fade.Advance(stepWord);
    auto* held = voice;
    auto* owner = car;
    auto& e = environment;
    math::WithPrecision([&]<class Real> {
        if (held == nullptr) {
            if (owner->body->hornRequest &&
                R<Real>(Calculation(restedAt) + 3) < owner->clock &&
                R<Real>(Calculation(nextAttempt) + 3) < owner->clock && allowed) {
                for (int index = 0, count = e.listenerCount; index < count;
                     count = e.listenerCount, ++index) {
                    if (index >= e.listenerCount) continue;
                    auto* listener = e.listeners[index];
                    if (listener == nullptr || !(listener->body->extent > 10) ||
                        Notices(index) == 0)
                        continue;
                    const Calculation roll =
                        math::RandomScaledFrom_45d9e0(1, &e.randomState);
                    if (!(roll < e.hornProbability)) {
                        const Calculation after =
                            R<Real>(Calculation(e.lastHornStart) + e.hornRestBias);
                        if (!(after < car->clock)) {
                            const float clock = car->clock;
                            Copy(nextAttempt, clock);
                            continue;
                        }
                    }
                    const unsigned horn = car->body->hornType;
                    active = 1;
                    const Calculation random = math::RandomScaledFrom_45d9e0(
                        std::bit_cast<float>(0x40333333u), &e.randomState);
                    duration = F(R<Real>(random + e.hornDurationBias));
                    BeginHonk(horn);
                }
            }
        } else if (!(R<Real>(Calculation(startedAt) + duration) > owner->clock &&
                     active != 0)) {
            if (forced == 0 && fading == 0) EndHonk();
        }
    });
    if (fading != 0 && fade.complete != 0) ReleaseVoice();
}
void NativeTrafficHornSound::UpdateParameters() {
    auto* held = voice;
    if (held == nullptr) return;
    auto& e = environment;
    const unsigned* packed = packedParameters;
    const int pitch = packed ? PitchMultiplier(packed[2] & 0xffff, e.pitch) : 0;
    held->parameters[2] = Clamp(pitch, 0, 0x4000);
    packed = packedParameters;
    const int level = packed ? int(packed[1] & 0x7fff) : 0;
    const int volume = math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(
            math::IntegerFloatProduct<Real>(level, fade.value));
    });
    voice->parameters[1] = Clamp(volume, 0, 0x7fff);
    packed = packedParameters;
    int gated = 0;
    if (packed) {
        const bool open = e.services.GateOpen();
        const unsigned word = *static_cast<const volatile unsigned*>(packed);
        if (open) gated = int(word & 0xffff);
    }
    voice->parameters[3] = Clamp(gated, 0, 0xffff);
    auto* node = voice;
    if (node->inner != nullptr) e.services.Submit(SignalVoiceKind::TrafficHorn, *node);
}
void NativeTrafficHornSound::PublishLimit() { levels[2] = voice ? 0x7fff : 0; }
}  // namespace nfs::audio
