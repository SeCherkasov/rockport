#include "game/ai/spawn/spawn_runtime.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/random.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::ai::spawn {
namespace {
template <class T> T Read(const void* source, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(source) + offset, sizeof value);
    return value;
}
int TrafficCount(const world::RoadLaneProfile* profile) {
    int count = 0;
    for (unsigned lane = 0; lane < profile->count; ++lane)
        if ((Read<unsigned>(profile, 4 + lane * 4) & 15u) == 1u)
            ++count;
    return count;
}
} // namespace
// 0x00419FC0: evaluate bounds, road obstruction and each live vehicle gap.
bool CheckPosition(const AdmissionRuntime& runtime, AdmissionArguments& arguments) {
    return math::WithPrecision([&]<class Real> {
        float base[3]{};
        OutputArgument output{base};
        runtime.basePosition(runtime.context, output);
        const float* const point = arguments.point;
        const Real z = Real(base[2]) - point[2], x = Real(base[0]) - point[0];
        const float squared = static_cast<float>(x * x + z * z);
        const Real distance = static_cast<Real>(math::SquareRootRaw(squared));
        if ((arguments.bounded & 0xffu) != 0 &&
            (distance < *runtime.minimumDistance || distance > *runtime.maximumDistance))
            return false;
        const float roadPoint[2]{point[2], -point[0]};
        if (runtime.roadProbe(runtime.context, roadPoint, 13, 0) != 0)
            return false;
        std::uintptr_t cursor = reinterpret_cast<std::uintptr_t>(*runtime.vehicles);
        const unsigned initialCount = *runtime.vehicleCount;
        if (cursor == cursor + std::uintptr_t(initialCount) * sizeof(Vehicle*))
            return true;
        for (;;) {
            auto* const item = *reinterpret_cast<Vehicle* const volatile*>(cursor);
            if ((item->table->IsActive(item) & 0xffu) != 0) {
                Driver* const driver = item->table->ReadDriver(item);
                Body* const body = item->table->ReadBody(item);
                if (driver != nullptr && body != nullptr) {
                    TagRecord* const record = body->table->ReadRecord(body);
                    if (record != nullptr) {
                        PositionSource* const target = driver->table->ReadTarget(driver);
                        const float* const where = target->table->ReadPosition(target);
                        arguments.squaredGap =
                            static_cast<float>(math::geometry::SquaredDistance(arguments.point, where));
                        float threshold = 1600.0f;
                        if ((arguments.measure & 0xffu) != 0 && record->kind == 1) {
                            if ((item->table->MatchesSpawn(item) & 0xffu) != 0)
                                threshold = 225.0f;
                            else if ((record->first == arguments.first ||
                                      record->alternateFirst == arguments.first) &&
                                     record->second == arguments.second)
                                threshold = 225.0f;
                            else
                                threshold = 25.0f;
                        }
                        if (arguments.squaredGap < threshold)
                            return false;
                    }
                }
            }
            cursor += sizeof(Vehicle*);
            const auto end = reinterpret_cast<std::uintptr_t>(*runtime.vehicles) +
                             std::uintptr_t(*runtime.vehicleCount) * sizeof(Vehicle*);
            if (cursor == end)
                return true;
        }
    });
}
bool CheckPosition(const AdmissionRuntime& runtime, const float* point, unsigned measure, int first,
                   int second, bool bounded) {
    AdmissionArguments arguments{point, measure, first, second, {bounded ? 1u : 0u}};
    return CheckPosition(runtime, arguments);
}
unsigned PickSegmentPoint(const CandidateRuntime& runtime, SegmentArguments& arguments) {
    const short number = *arguments.number;
    const auto* const segment =
        runtime.road.records.segments(runtime.road.records.context) + std::ptrdiff_t(number) * 22;
    const unsigned draw = runtime.random->Next();
    float* const position = arguments.position;
    arguments.drawn = draw;
    math::WithPrecision([&]<class Real> {
        const float value =
            static_cast<float>(static_cast<Real>(double(static_cast<int>(draw)) * double(0x1p-16f)));
        std::memcpy(position, &value, 4);
    });
    world::RoadLaneProfile* profiles[2];
    world::ResolveRoadProfiles(runtime.road, segment, profiles);
    const int first = TrafficCount(profiles[0]), second = TrafficCount(profiles[1]);
    const int count = first > second ? first : second;
    const unsigned previous = *runtime.laneCursor;
    const unsigned lane = previous % (count < 1 ? 1u : static_cast<unsigned>(count));
    *runtime.laneCursor = previous + 1u;
    world::ResolveRoadProfiles(runtime.road, segment, profiles);
    unsigned reply = 0;
    int wanted = static_cast<int>(lane);
    for (unsigned index = 0; index < profiles[0]->count; ++index) {
        if ((Read<unsigned>(profiles[0], 4 + index * 4) & 15u) == 1u) {
            if (wanted <= 0) {
                reply = index;
                break;
            }
            --wanted;
        }
    }
    *arguments.lane = static_cast<unsigned char>(reply);
    return (reply & ~0xffu) | 1u;
}
// 0x0042FA40: output pointers are captured at their original late boundaries.
bool GetSpawnLocation(const CandidateRuntime& runtime, LocationArguments& arguments, unsigned incomingReply) {
    runtime.refresh(runtime.context, incomingReply);
    const int count = *runtime.highWater;
    if (count <= 0)
        return false;
    const unsigned product = runtime.random->Next() * static_cast<unsigned>(count);
    const int index = std::bit_cast<int>(product) >> 16;
    short* const segment = arguments.segment;
    const short picked = Read<short>(runtime.slots + index, 0);
    *reinterpret_cast<volatile short*>(segment) = picked;
    if (picked < 0)
        return false;
    const auto* const record =
        runtime.road.records.segments(runtime.road.records.context) + std::ptrdiff_t(picked) * 22;
    if (Read<short>(record, 6) == -1)
        return false;
    unsigned* const position = arguments.position;
    signed char* const direction = arguments.direction;
    SegmentArguments placement{
        {segment}, reinterpret_cast<unsigned char*>(direction), reinterpret_cast<float*>(position)};
    if ((PickSegmentPoint(runtime, placement) & 0xffu) == 0)
        return false;
    world::WRoadNav* const nav = runtime.navigator.construct(runtime.navigator.context);
    bool credit = true;
    try {
        const unsigned progress = *position;
        nav->navigationMode = 1;
        nav->laneType = 1;
        world::WRoadNav::InitializeAtSegment(nav, static_cast<unsigned short>(*segment),
                                             static_cast<unsigned char>(*direction), progress);
        unsigned point[3];
        point[1] = Read<unsigned>(nav->position, 4);
        const unsigned x = Read<unsigned>(nav->position, 0), z = Read<unsigned>(nav->position, 8);
        const bool ready = nav->field_50 != 0;
        point[0] = x;
        point[2] = z;
        const bool valid = ready && CheckPosition(*runtime.admission, reinterpret_cast<const float*>(point),
                                                  1, static_cast<signed char>(*direction),
                                                  static_cast<signed char>(nav->segmentEnd), true);
        credit = false;
        runtime.navigator.destroy(runtime.navigator.context, nav);
        return valid;
    } catch (...) {
        if (credit) {
            credit = false;
            runtime.navigator.destroy(runtime.navigator.context, nav);
        }
        throw;
    }
}
bool GetSpawnLocation(const CandidateRuntime& runtime, short* segment, signed char* direction,
                      unsigned* position) {
    LocationArguments arguments{segment, direction, position};
    return GetSpawnLocation(runtime, arguments);
}
} // namespace nfs::ai::spawn
