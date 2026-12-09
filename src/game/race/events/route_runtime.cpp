#include "game/race/events/route_runtime.h"
#include "game/race/events/route_math.h"
#include "game/math/legacy/rawmath.h"
#include <array>
#include <bit>
#include <iterator>
#include <map>
#include <set>
namespace nfs::race {
float MeasureCheckpointRoute(RouteNavigation& nav, RouteRoads& roads, const RouteVector* positions,
                             const RouteVector* headings, unsigned from, unsigned to,
                             unsigned char& invalid) {
    nav.Configure(6, 1, 2);
    const float* start = positions[from].value;
    const float* goal = positions[to].value;
    const float* heading = headings[from].value;
    float distance = float(math::SquareRootRaw(RouteStraightSquare(start, goal)));
    nav.Initialize(start, heading);
    if (!nav.Valid()) {
        invalid = 1;
        return distance;
    }
    float lap = 0;
    if (from == to) {
        const short segment = nav.Segment();
        const float span = RouteSpan(roads.SegmentLength(segment), roads.SegmentScale());
        do {
            const float step = RouteStep(nav.SegmentPosition(), span, 1.0f, 0x1.47ae14p-7f);
            nav.Advance(step, heading);
            lap = RouteStoredSum(step, lap);
        } while (nav.Segment() == segment);
    }
    std::array<unsigned char, 32> allowed;
    allowed.fill(1);
    std::map<float, std::set<short>> paths;
    bool last = true;
    unsigned count;
    for (;;) {
        if (!nav.Find(goal, headings[to].value, allowed)) {
            count = last ? unsigned(paths.size()) : 0;
            break;
        }
        nav.MarkPath();
        distance = nav.RemainingDistance();
        const unsigned char shortcut = nav.FirstMarkedSlot();
        last = shortcut == 0xff;
        if (!last)
            allowed[shortcut] = 0;
        std::set<short> keys;
        for (unsigned short segment : nav.CrossedSegments()) {
            if ((roads.SegmentFlags(segment) & 1) == 0)
                keys.insert(roads.RoadKey(segment));
        }
        // Equal lengths retain the first path, as the original float-key tree.
        paths.emplace(distance, std::move(keys));
        if (last) {
            count = unsigned(paths.size());
            break;
        }
    }
    distance = RouteStoredSum(lap, distance);
    if (count == 0)
        invalid = 1;
    else if (count > 1) {
        auto shorter = paths.begin(), longer = std::next(shorter);
        for (; longer != paths.end(); ++shorter, ++longer) {
            std::set<short> difference;
            for (short road : shorter->second)
                if (!longer->second.contains(road))
                    difference.insert(road);
            const float gap = RouteStoredDifference(longer->first, shorter->first);
            math::Calculation sum = 0;
            for (short road : difference)
                sum = RouteAddWeight(sum, roads.RoadWeight(road), roads.WeightScale());
            int scale;
            if (RouteWeightScale(sum, gap, roads.FixedPointScale(), scale))
                for (short road : difference)
                    roads.SetRoadScale(road, static_cast<unsigned short>(scale));
        }
    }
    return distance;
}
void MeasureRouteLengths(RaceLengths& lengths, const RouteVector* positions, const RouteVector* headings,
                         unsigned count, RouteLengthServices& source, unsigned char& invalid) {
    float total = 0;
    const bool closed = source.ClosedRoute();
    const unsigned segments = closed ? count : count - 1;
    for (unsigned i = 0; i < segments; ++i) {
        const float length = source.Measure(positions, headings, i, i % (count - 1) + 1, invalid);
        lengths.segments[i] = length;
        total = RouteStoredSum(length, total);
    }
    if (!closed) {
        lengths.total = lengths.excludingFirst = lengths.excludingLast = total;
    } else {
        lengths.excludingFirst = RouteStoredDifference(total, lengths.segments[0]);
        lengths.excludingLast = RouteStoredDifference(total, lengths.segments[count - 1]);
        const int additional = std::bit_cast<int>(unsigned(source.LapCount()) - 1u);
        lengths.total = RouteRaceTotal(additional, lengths.excludingFirst, lengths.excludingLast);
    }
}
void DetermineRouteLength(RouteLengthState& state, RouteLengthServices& source) {
    state.nodes.clear();
    state.lengths = {};
    state.invalid = 0;
    source.OpenBookkeeping();
    if (!source.HasParameters() || !source.HasFinish())
        return;
    source.PublishRunning();
    const unsigned inner = source.RoutePointCount(), count = inner + 2;
    RouteVector positions[18], headings[18];
    source.StartPosition(positions[0].value);
    source.StartHeading(headings[0].value);
    source.FinishPosition(positions[count - 1].value);
    source.FinishHeading(headings[count - 1].value);
    for (unsigned i = 0; i < inner; ++i) {
        source.RoutePosition(i, positions[i + 1].value);
        source.RouteHeading(i, headings[i + 1].value);
    }
    MeasureRouteLengths(state.lengths, positions, headings, count, source, state.invalid);
    source.MarkRoads(positions[count - 1], headings[count - 1]);
    source.CollectNodes(state.nodes);
}
void MarkRouteRoads(RouteNavigation& nav, RouteRoads& roads, const float* position, const float* heading) {
    nav.Configure(6, 1, 2);
    nav.Initialize(position, heading);
    const float zero[3]{};
    if (nav.Valid())
        for (int turn = 0; turn < 100; ++turn) {
            nav.Advance(1.0f, zero);
            const short row = nav.Segment();
            roads.SetSegmentFlags(row, roads.SegmentFlags(row) | 0x8000u);
            unsigned flags = roads.SegmentFlags(row);
            if (nav.Direction() == 1)
                flags |= 4;
            else
                flags &= 0xfffbu;
            roads.SetSegmentFlags(row, static_cast<unsigned short>(flags));
        }
}
} // namespace nfs::race

#include "game/math/precision_arithmetic.h"
namespace nfs::race {
math::Calculation RemainingRouteDistance(const RouteDistanceState& state, RouteRoads& roads) {
    if (state.mode != 3 || state.path == nullptr)
        return 0;
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using math::Calculation;
        using math::RoundCalculation;
        bool started = false;
        Calculation total = 0;
        for (int index = 0; index < state.count; ++index) {
            const unsigned short section = state.path[index];
            Calculation value = 1;
            float behind = 0;
            if (int(section) ==
                (state.sourceSegmentField ? *state.sourceSegmentField : state.sourceSegment)) {
                behind = state.sourceProgressField ? *state.sourceProgressField : state.sourceProgress;
                started = true;
            }
            const bool finished = section == state.targetSegment;
            if (finished)
                value = state.targetProgressField ? *state.targetProgressField : state.targetProgress;
            if (started) {
                value = RoundCalculation<Real>(value - Calculation(behind));
                if (value < 0)
                    value = 0;
                const int segment = section;
                const Calculation length =
                    math::IntegerFloatProduct<Real>(roads.SegmentLength(segment), roads.PathLengthScale());
                value = RoundCalculation<Real>(value * length);
                if (roads.SegmentFlags(segment) & 0x80u) {
                    const short key = roads.RoadKey(section);
                    const unsigned scaled = unsigned(roads.RoadScale(key)) << 8;
                    const Calculation scale =
                        math::IntegerFloatProduct<Real>(static_cast<int>(scaled), 0x1p-16f);
                    value = RoundCalculation<Real>(value * scale);
                }
                total = RoundCalculation<Real>(total + value);
            }
            if (finished)
                break;
        }
        return total;
    });
}
} // namespace nfs::race
namespace nfs::race {
float NavigatedRouteLengthServices::Measure(const RouteVector* positions, const RouteVector* headings,
                                            unsigned from, unsigned to, unsigned char& invalid) {
    return MeasureCheckpointRoute(BeginNavigation(), roads, positions, headings, from, to, invalid);
}
void NavigatedRouteLengthServices::MarkRoads(const RouteVector& position, const RouteVector& heading) {
    MarkRouteRoads(BeginNavigation(), roads, position.value, heading.value);
}
} // namespace nfs::race
