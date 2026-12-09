#include "game/world/roads/road_sampling.h"
#include "game/world/roads/road_navigator_placement.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* p, std::ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(p) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float stored = value;
    return stored;
}
void Interpolate(const float* start, const float* end, float amount, float* output) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            output[i] = Narrow((Real(end[i]) - Real(start[i])) * Real(amount) + Real(start[i]));
    });
}
void Curve(const RoadSamplingSource& source, const float* start, const float* end, const void* segment,
           math::USpline& spline) {
    float endControl[3], startControl[3];
    RoadControlVector(source, segment, false, endControl);
    RoadControlVector(source, segment, true, startControl);
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            endControl[i] = Narrow(Real(end[i]) + Real(endControl[i]));
        for (unsigned i = 0; i < 3; ++i)
            startControl[i] = Narrow(Real(start[i]) + Real(startControl[i]));
    });
    spline.SetGeometry(reinterpret_cast<const unsigned*>(start),
                       reinterpret_cast<const unsigned*>(startControl),
                       reinterpret_cast<const unsigned*>(end), reinterpret_cast<const unsigned*>(endControl));
}
template <class Real> Real Distance(const float* a, const float* b) {
    const Real x = Real(a[0]) - Real(b[0]), y = Real(a[1]) - Real(b[1]), z = Real(a[2]) - Real(b[2]);
    return Real(math::SquareRootRaw(Narrow((z * z + y * y) + x * x)));
}
} // namespace
void RoadControlVector(const RoadSamplingSource& source, const void* segment, bool start, float* output) {
    const unsigned magnitude = Read<std::uint16_t>(segment, start ? 0xe : 0xc);
    int axis[3];
    for (unsigned i = 0; i < 3; ++i)
        axis[i] = Read<std::int8_t>(segment, (start ? 0x13 : 0x10) + i);
    math::WithPrecision([&]<class Real>() {
        // Stock 890BF0 is the published binary32 coefficient, not a live divide.
        const Real scale = (Real(magnitude) * Real(source.controlScale(source.road.records.context, start))) *
                           Real(0x1.020408p-7f);
        for (unsigned i = 0; i < 3; ++i)
            output[i] = Narrow(Real(axis[i]) * scale);
    });
}
void BuildRoadSpline(const RoadSamplingSource& source, const void* segment, math::USpline& spline) {
    const unsigned first = Read<std::uint16_t>(segment, 0), second = Read<std::uint16_t>(segment, 2);
    const auto* nodes = source.road.records.nodes(source.road.records.context);
    Curve(source, reinterpret_cast<const float*>(nodes + first * 32),
          reinterpret_cast<const float*>(nodes + second * 32), segment, spline);
}
void SampleRoadCurve(const RoadSamplingSource& source, const float* start, const float* end,
                     const void* segment, float amount, float* output) {
    math::USpline curve{};
    Curve(source, start, end, segment, curve);
    float value[4];
    curve.Evaluate(std::bit_cast<unsigned>(amount), value);
    std::memcpy(output, value, 12);
}
void SampleRoadPoint(const RoadSamplingSource& source, const void* segment, float amount, float* output) {
    if (amount > 1)
        amount = 1;
    else if (amount < 0)
        amount = 0;
    const unsigned first = Read<std::uint16_t>(segment, 0), second = Read<std::uint16_t>(segment, 2);
    const auto* nodes = source.road.records.nodes(source.road.records.context);
    float start[3], end[3];
    std::memcpy(start, nodes + first * 32, 12);
    std::memcpy(end, nodes + second * 32, 12);
    if (Read<unsigned char>(segment, 0xb) & 1)
        SampleRoadCurve(source, start, end, segment, amount, output);
    else
        Interpolate(start, end, amount, output);
}
void SampleRoadPointAndTangent(const RoadSamplingSource& source, const void* segment, float amount,
                               float* point, float* tangent) {
    SampleRoadPoint(source, segment, amount, point);
    if (Read<unsigned char>(segment, 0xb) & 1) {
        math::USpline curve{};
        BuildRoadSpline(source, segment, curve);
        float value[4];
        curve.Tangent(std::bit_cast<unsigned>(amount), value);
        std::memcpy(tangent, value, 12);
    } else
        RoadSegmentDirection(source.road.records, segment, tangent);
}
float WalkRoadSpline(const RoadSamplingSource& source, const float* reference, float* moving, float* progress,
                     float span, unsigned segmentIndex) {
    return math::WithPrecision([&]<class Real>() {
        const auto* segments = source.road.records.segments(source.road.records.context);
        const auto* segment = segments + segmentIndex * 0x16u;
        float point[3], direction[3];
        for (unsigned i = 0; i < 3; ++i)
            point[i] = Narrow(Real(moving[i]) - Real(reference[i]));
        const Real scale = Real(Read<std::uint16_t>(segment, 4)) *
                           Real(source.road.lengthScale(source.road.records.context));
        const Real divisor = Real(1) > scale ? Real(1) : scale;
        float step = Narrow(Real(span) / divisor);
        const int forward = Read<std::int16_t>(segment, 8);
        RoadSegmentDirection(source.road.records, segments + std::ptrdiff_t(forward) * 0x16, direction);
        const Real dot = (Real(direction[2]) * Real(point[2]) + Real(direction[0]) * Real(point[0])) +
                         Real(direction[1]) * Real(point[1]);
        if (dot > 0)
            step = Narrow(-Real(step));
        float best = Narrow(Distance<Real>(moving, reference));
        const Real initial = Real(step) + Real(*progress);
        float travel = Narrow(initial);
        if (!(initial > 0))
            return best;
        for (;;) {
            if (!(travel < 1))
                return best;
            SampleRoadPoint(source, segment, travel, point);
            const Real reached = Distance<Real>(point, reference);
            if (reached > Real(best))
                return best;
            best = Narrow(reached);
            const Real next = Real(travel) + Real(step);
            std::memcpy(moving, point, 12);
            *progress = travel;
            travel = Narrow(next);
            if (!(next > 0))
                return best;
        }
    });
}
} // namespace nfs::world
