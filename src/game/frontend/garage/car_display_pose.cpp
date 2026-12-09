#include "game/frontend/garage/car_display_pose.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/transforms/transform.h"
#include <bit>
#include <cstring>

namespace nfs::frontend {
namespace {
float Value(unsigned bits) { return std::bit_cast<float>(bits); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
void Identity(unsigned* target) {
    for (unsigned i = 0; i < 16; ++i) target[i] = i % 5 == 0 ? 0x3f800000u : 0;
}
template<class Real> int Angle(float degrees) {
    // Read-only 893348 = 65536.0; retain the F32 input and integer /360.
    return math::IntegerConversion::ToInt32(
        math::RoundCalculation<Real>(math::Calculation(degrees) * 65536.0f)) / 360;
}
template<class Real> float Add(float loaded, float memory) {
    const auto value = math::RoundCalculation<Real>(math::Calculation(loaded) + memory);
    const float answer = math::StoreCalculation32(value);
    return Value(math::SelectLoadedFloatNaN(Bits(loaded), Bits(memory), Bits(answer)));
}
bool CopyPosition(CarDisplayPoseRuntime& runtime, unsigned index, unsigned* output) {
    auto data = runtime.ReadPartFrame();
    if (data.attributes == nullptr) return false;
    const auto* source = data.rows + (index + 1) * 4;
    output[0] = source[0]; output[1] = source[1];
    output[2] = source[2]; output[3] = source[3];
    data = runtime.ReadPartFrame();
    const float* delta = runtime.FindPartDelta(data, int(index >> 1));
    if (delta == nullptr) delta = runtime.DefaultPartDelta();
    const float adjustment = *delta;
    output[3] = 0x3f800000u;
    output[2] = math::WithPrecision([&]<class Real>() {
        return Bits(Add<Real>(adjustment, Value(output[2])));
    });
    return true;
}
bool CopyExtent(CarDisplayPoseRuntime& runtime, unsigned index, float& output) {
    const auto data = runtime.ReadPartFrame();
    if (data.attributes == nullptr) return false;
    const auto* source = data.rows + (index + 1) * 4;
    volatile unsigned copied[4];
    copied[0] = source[0]; copied[1] = source[1];
    const unsigned z = source[2]; copied[3] = source[3];
    // W crosses an FLD32/FST32 boundary; raw MOV would retain signalling NaN.
    volatile math::Calculation wide = Value(copied[3]);
    output = math::StoreCalculation32(wide);
    copied[2] = z;
    return true;
}
}
unsigned GarageHeadingAngle(int mode) {
    // PickByMode_7A2160 supplies the same heading to the backdrop and the car.
    const float degrees = mode == 2 ? Value(0x43976d32u) :
        ((mode == 3 || mode == 5) ? 0.0f : Value(0x4306699au));
    return math::WithPrecision([&]<class Real>() { return Angle<Real>(degrees); });
}
void UpdateCarDisplayPoseNative(CarDisplayPoseRig rig,
    const volatile unsigned& blocked, CarDisplayPoseRuntime& runtime,
    CarDisplayPoseGlobals globals) {
    if (!runtime.RigFieldAddressValid() || rig.selection == -1 || blocked != 0) {
        rig.refused = 0; return;
    }
    if (globals.pending != 0) globals.pending = 0;
    unsigned corners[4][4], probe[4];
    float dropped = 0, raised = 0;
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 4; ++i) {
            if (!CopyPosition(runtime, i, corners[i])) {
                corners[i][0] = corners[i][1] = corners[i][2] = 0;
                corners[i][3] = 0x3f800000u;
            }
            float lift;
            if (!CopyExtent(runtime, i, lift)) lift = 1.5f;
            dropped = Add<Real>(dropped, lift);
            corners[i][3] = 0x3f800000u;
            raised = Add<Real>(raised, Value(corners[i][2]));
        }
        rig.flag580 = 0; rig.flag584 = 0;
        probe[0] = globals.probeX; probe[1] = globals.probeY;
        const auto a = math::RoundCalculation<Real>(math::Calculation(dropped) * 0.25f);
        const auto b = math::RoundCalculation<Real>(math::Calculation(raised) * 0.25f);
        auto difference = math::RoundCalculation<Real>(a - b);
        if ((Bits(dropped) & 0x7fffffffu) > 0x7f800000u &&
            (Bits(raised) & 0x7fffffffu) > 0x7f800000u)
            difference = Value(math::SelectLoadedFloatNaN(Bits(dropped), Bits(raised),
                Bits(math::StoreCalculation32(difference))));
        // Read-only sharedFloat0p025 is binary32 0x3ccccccd.
        probe[2] = Bits(math::StoreCalculation32(math::RoundCalculation<Real>(
            difference - math::Calculation(Value(0x3ccccccdu)))));
    });
    alignas(16) unsigned heading[16], body[16];
    Identity(heading);
    int mode = runtime.ReadMode();
    // Read-only original operands: 8B719C/8B7180, 8B71E0/8B71A8,
    // 8B71D8 and 8B71DC. They are exact binary32 words, not author data.
    auto angle = [&](float degrees) {
        return math::WithPrecision([&]<class Real>() { return Angle<Real>(degrees); });
    };
    math::eRotateZ(heading, heading, GarageHeadingAngle(mode));
    math::eMulVector3(probe, heading, probe);
    std::memcpy(rig.position, probe, 12);
    Identity(body);
    mode = runtime.ReadMode();
    math::eRotateZ(body, body, angle(mode == 5 ? Value(0x43aa0000u) : Value(0x43987c22u)));
    mode = runtime.ReadMode();
    math::eRotateX(body, body, angle(mode == 5 ? Value(0xbec25df2u) : 0.0f));
    mode = runtime.ReadMode();
    math::eRotateY(body, body, angle(mode == 5 ? Value(0xb94a600bu) : 0.0f));
    reinterpret_cast<const math::Matrix4*>(body)->CopyTo(
        *reinterpret_cast<math::Matrix4*>(rig.body));
    const int spin = angle(globals.wheelDegrees);
    alignas(16) unsigned first[4][16], second[4][16];
    for (unsigned i = 0; i < 4; ++i) {
        Identity(first[i]); Identity(second[i]);
        if (i <= 1) {
            math::eRotateZ(second[i], second[i], spin);
            math::eRotateZ(first[i], first[i], spin);
        }
        std::memcpy(first[i] + 12, corners[i], 16);
        std::memcpy(second[i] + 12, corners[i], 16);
    }
    for (unsigned i = 0; i < 4; ++i)
        reinterpret_cast<const math::Matrix4*>(first[i])->CopyTo(
            *reinterpret_cast<math::Matrix4*>(rig.firstBank[i]));
    for (unsigned i = 0; i < 4; ++i)
        reinterpret_cast<const math::Matrix4*>(second[i])->CopyTo(
            *reinterpret_cast<math::Matrix4*>(rig.secondBank[i]));
    runtime.NotifyPlacement(probe);
}
} // namespace nfs::frontend
