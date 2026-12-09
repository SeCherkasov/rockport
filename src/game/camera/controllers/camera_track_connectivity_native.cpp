#if defined(__x86_64__)
#include "core/hook.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
namespace nfs::camera {
namespace {
int Advance(int at, int step) { return std::bit_cast<int>(static_cast<unsigned>(at) + static_cast<unsigned>(step)); }
int Clamp(int at, int last) { const int lower = at > 0 ? at : 0; return lower > last ? last : lower; }
template<class Real> bool Near(const volatile float& first, const volatile float& second) {
    const auto difference = math::RoundCalculation<Real>(math::Calculation(first) - math::Calculation(second));
    // The original accepts unordered gaps as well as ordered <= tolerance.
    return !(std::fabs(difference) > math::Calculation(0.001f));
}
}
bool EntriesMatch_46d0a0(const void* first, int firstSide, const void* second, int secondSide) {
    return math::WithPrecision([&]<class Real>() {
        const auto* a = static_cast<const volatile unsigned char*>(first);
        const auto* b = static_cast<const volatile unsigned char*>(second);
        if (a[0] != b[0] || a[4] != b[4] || a[5] != b[5]) return false;
        constexpr unsigned bases[] = {0x1c, 0x34};
        for (unsigned axis = 0; axis != 3; ++axis) {
            for (unsigned base : bases) {
                const auto* x = reinterpret_cast<const volatile float*>(a + base + static_cast<unsigned>(firstSide) * 12 + axis * 4);
                const auto* y = reinterpret_cast<const volatile float*>(b + base + static_cast<unsigned>(secondSide) * 12 + axis * 4);
                if (!Near<Real>(*x, *y)) return false;
            }
        }
        return true;
    });
}
const volatile float& CameraTrackSide::Coordinate(unsigned offset) const {
    return *reinterpret_cast<const volatile float*>(static_cast<const unsigned char*>(record) + offset + side * 4);
}
bool CameraTrackSide::Joins(const CameraTrackSide& other) const {
    return math::WithPrecision([&]<class Real>() {
        if (!Near<Real>(Coordinate(0x14), other.Coordinate(0x14))) return false;
        if (!Near<Real>(Coordinate(0x4c), other.Coordinate(0x4c))) return false;
        if (!Near<Real>(Coordinate(0x54), other.Coordinate(0x54))) return false;
        return EntriesMatch_46d0a0(record, std::bit_cast<int>(side), other.record, std::bit_cast<int>(other.side));
    });
}
bool CameraJoinedTrackWalk::CaptureDirection(CameraJoinedWalkArguments& incoming) {
    const auto subject = incoming.subjectOrRate;
    const float rate = *reinterpret_cast<const volatile float*>(subject + 0x70);
    // FST32 quiets a signalling NaN before publishing the scratch word.
    unsigned bits = std::bit_cast<unsigned>(rate);
    if ((bits & 0x7f800000u) == 0x7f800000u && (bits & 0x7fffffu)) bits |= 0x400000u;
    incoming.subjectOrRate = bits;
    return !(rate < 0.0f) && !std::isnan(rate);
}
void CameraJoinedTrackWalk::VisitNeighbours(int start, const volatile std::uintptr_t& anchorCell) const {
    int at = Advance(start, step);
    while (at == Clamp(at, last)) {
        const auto* cursor = track->RecordAt(at);
        if (*reinterpret_cast<const volatile unsigned char*>(cursor) == 0) break;
        const auto* const anchor = reinterpret_cast<const CameraCutRecord*>(anchorCell);
        if (!CameraTrackSide{anchor, side}.Joins({cursor, side ^ 1})) break;
        at = Advance(at, step);
    }
}
math::Calculation CameraJoinedTrackWalk::FinishRate(const volatile std::uintptr_t& rateCell) {
    const float first = std::bit_cast<float>(static_cast<unsigned>(rateCell));
    const float second = std::bit_cast<float>(static_cast<unsigned>(rateCell));
    const float absolute = first < 0.0f ? -second : second;
    if (!(absolute > 0.0001f)) return 1000.0;
    return math::WithPrecision([&]<class Real>() {
        const float rate = std::bit_cast<float>(static_cast<unsigned>(rateCell));
        const auto reply = math::RoundCalculation<Real>(0.0 / math::Calculation(rate));
        return reply < 0.0 ? 0.0 : reply;
    });
}
math::Calculation CameraJoinedTrackWalk::Evaluate(CameraJoinedWalkArguments& incoming) {
    const bool forward = CaptureDirection(incoming);
    CameraJoinedTrackWalk walk;
    walk.step = forward ? 1 : -1; walk.side = forward ? 1 : 0;
    const unsigned distanceBits = static_cast<unsigned>(incoming.distanceOrAnchor);
    walk.track = incoming.track;
    volatile float search = std::bit_cast<float>(distanceBits);
    const int index = CameraCutTrack::FindSegmentArguments(walk.track, search);
    walk.last = static_cast<int>(walk.track->count) - 1;
    incoming.distanceOrAnchor = index == Clamp(index, walk.last)
        ? reinterpret_cast<std::uintptr_t>(walk.track->RecordAt(index)) : 0;
    walk.VisitNeighbours(index, incoming.distanceOrAnchor);
    return FinishRate(incoming.subjectOrRate);
}
bool CameraTrackSidesJoined(const void* a, unsigned ai, const void* b, unsigned bi) {
    return CameraTrackSide{a, ai}.Joins({b, bi});
}
math::Calculation WalkCameraJoinedTrack(CameraCutTrack* track, void*, unsigned distance, void* subject) {
    CameraJoinedWalkArguments args{track, 0, distance, reinterpret_cast<std::uintptr_t>(subject)};
    return CameraJoinedTrackWalk::Evaluate(args);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00477ee0, nfs::camera::CameraTrackSidesJoined);
NFS_DIAGNOSTIC_CODE(0x00477ee0, nfs::camera::CameraTrackSidesJoined);
NFS_BIND_CODE(0x004789c0, nfs::camera::WalkCameraJoinedTrack);
NFS_DIAGNOSTIC_CODE(0x004789c0, nfs::camera::WalkCameraJoinedTrack);
#endif
