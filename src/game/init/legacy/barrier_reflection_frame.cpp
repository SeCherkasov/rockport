#include "game/init/legacy/barrier_reflection_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "game/world/collision/wcollisionmgr.h"
#include <bit>
#include <cmath>

namespace nfs::init {
void SendBarrierReflections(const world::WorldQueryScene& scene, ReflectionListeners& listeners,
                            float startW, float endW, float normalW) {
    math::WithPrecision([&]<class Real>() {
        const auto round = math::RoundCalculation<Real>;
        const auto load = [](float value) {
            volatile math::Calculation wide = value;
            return wide;
        };
        // FMUL sees two quiet register operands; FADD still sees the raw
        // binary32 memory operand. Keep their distinct NaN payload rules.
        const auto multiplyRegisters = [&](double left, double right) {
            const double result = round(left * right);
            if (!std::isnan(left) || !std::isnan(right)) return result;
            return double(std::bit_cast<float>(math::SelectLoadedFloatNaN(
                std::bit_cast<unsigned>(float(left)), std::bit_cast<unsigned>(float(right)),
                std::bit_cast<unsigned>(float(result)))));
        };
        const auto addMemory = [&](double left, float right) {
            const double result = round(left + double(right));
            if (!std::isnan(left) || !std::isnan(right)) return result;
            return double(std::bit_cast<float>(math::SelectLoadedFloatNaN(
                std::bit_cast<unsigned>(float(left)), std::bit_cast<unsigned>(right),
                std::bit_cast<unsigned>(float(result)))));
        };
        for (int i = 0; i < listeners.Count(); ++i) {
            world::CollisionContact contact;
            world::Construct_4048c0(&contact);
            const auto* from = listeners.Point(i);
            const auto* to = listeners.Direction(i);
            // FLD/FCHS/FSTP quiets signaling NaNs; the other axes are word copies.
            float segment[] = {math::StoreCalculation32(-load(from[1])), from[2], from[0], startW,
                               math::StoreCalculation32(-load(to[1])), to[2], to[0], endW};
            double reach = round(std::fabs(load(listeners.Range(i))) * 0.4f);
            if (reach > 20) reach = 20;
            else if (reach < 4) continue;
            for (unsigned j = 0; j < 4; ++j) {
                const double offset = multiplyRegisters(load(segment[4+j]), reach);
                segment[4+j] = math::StoreCalculation32(addMemory(offset, segment[j]));
            }
            endW = segment[7];
            if (!world::CheckWorldSegment(scene, 0, segment, contact, 2)) continue;
            const auto normal = [&](unsigned j) { return double(std::bit_cast<float>(contact.normal[j])); };
            double dot = round(normal(3) * normalW);
            dot = round(dot + round(normal(1) * to[2]));
            dot = round(dot + round(normal(2) * to[0]));
            dot = round(dot + round(normal(0) * -double(to[1])));
            if (!(std::fabs(dot) < 0.2f)) listeners.Deliver(i, contact.unknown4c);
        }
    });
}
}
