#include "game/ai/pursuit/circle_placement.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/stl/algorithms/byte_record_sort.h"
#include <bit>

namespace nfs::ai::formation {
namespace {
int CompareAngle(const void* left, const void* right) {
    return static_cast<const CircleRecord*>(left)->angle > static_cast<const CircleRecord*>(right)->angle
               ? 1
               : -1;
}
int CompareDistance(const void* left, const void* right) {
    return static_cast<const CircleRecord*>(left)->distance >
                   static_cast<const CircleRecord*>(right)->distance
               ? 1
               : -1;
}
} // namespace

float CircleSpacing(int count) {
    return math::WithPrecision([&]<class Real>() {
        constexpr double fullTurn = std::bit_cast<double>(0x401921fb4d12d84aull);
        const Real quotient = static_cast<Real>(fullTurn / static_cast<math::Calculation>(count));
        const volatile float step = quotient;
        return static_cast<float>(step);
    });
}

void ClampCircleRadii(volatile float& inner, volatile float& outer) {
    math::WithPrecision([&]<class Real>() {
        if (3.0f > inner)
            inner = 3.0f;
        const Real raised = Real(inner) + Real(1);
        if (raised > outer)
            outer = static_cast<float>(raised);
    });
}

void CircleOffset(int cursor, float step, const volatile unsigned& radius, float* offset) {
    math::WithPrecision([&]<class Real>() {
        const Real angle = static_cast<Real>(math::Calculation(cursor) * step);
        const math::Calculation sine = ::nfs::Sine(angle);
        const Real x = static_cast<Real>(sine * std::bit_cast<float>(static_cast<unsigned>(radius)));
        const volatile float roundedX = x;
        offset[0] = roundedX;
        const math::Calculation cosine = ::nfs::Cosine(angle);
        const Real z = static_cast<Real>(cosine * std::bit_cast<float>(static_cast<unsigned>(radius)));
        const volatile float roundedZ = z;
        offset[2] = roundedZ;
    });
}

void PlaceCircle(CirclePlacementInput& input, const CirclePublication& publication) {
    const int count = input.cursor;
    CircleRecord* const heldRecords = input.records;
    stl::ByteRecordSort::Sort(heldRecords, count, sizeof(CircleRecord), CompareAngle);
    int anchor = 0;
    math::Calculation best = 4;
    for (int index = 0; index < count; ++index) {
        const math::Calculation angle = heldRecords[index].angle;
        const math::Calculation magnitude = angle < 0 ? -angle : angle;
        const volatile float rounded = magnitude;
        if (magnitude < best) {
            best = rounded;
            anchor = index;
        }
    }
    const int currentCount = input.cursor;
    input.cursor = 0;
    const float step = CircleSpacing(currentCount);
    if (count <= 0)
        return;
    CircleRecord* records = heldRecords;
    float offset[3] = {0, 0, 0};
    for (int iteration = 0; iteration < count; ++iteration) {
        CircleRecord& record = records[(iteration + anchor) % count];
        offset[1] = 0;
        CircleOffset(input.cursor, step, input.radius, offset);
        publication.place(publication.context, record.vehicle, offset);
        publication.clear(publication.context, record.vehicle, publication.zeroVector);
        publication.commit(publication.context, record.vehicle);
        input.cursor = iteration + 1;
        if (iteration + 1 < count)
            records = input.records;
    }
}

unsigned char PlaceConcentricCircles(std::span<CircleRecord> records, int count, const volatile float& inner,
                                     const volatile float& outer, const CirclePublication& publication) {
    const int found = static_cast<int>(records.size());
    if (found == 0)
        return 0;
    int outside = 0;
    int inside = found;
    if (found > count) {
        stl::ByteRecordSort::Sort(records.data(), found, sizeof(CircleRecord), CompareDistance);
        outside = found - count;
        CirclePlacementInput input{records.data(), outside,
                                   *reinterpret_cast<const volatile unsigned*>(&outer)};
        PlaceCircle(input, publication);
        inside = count;
    }
    CirclePlacementInput input{records.data() + outside, inside,
                               *reinterpret_cast<const volatile unsigned*>(&inner)};
    PlaceCircle(input, publication);
    return 1;
}
} // namespace nfs::ai::formation
