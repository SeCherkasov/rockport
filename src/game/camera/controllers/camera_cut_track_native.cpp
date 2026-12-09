#if defined(__x86_64__)
#include "core/hook.h"
#include "game/camera/controllers/camera_cut_track.h"
#include "game/camera/controllers/camera_track_runtime.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
namespace nfs::camera {
namespace {
CameraTrackRuntime runtime{};
using Word = unsigned __attribute__((may_alias));
float Quiet(float value) {
    unsigned word = std::bit_cast<unsigned>(value);
    if ((word & 0x7f800000u) == 0x7f800000u && (word & 0x7fffffu)) word |= 0x400000u;
    return std::bit_cast<float>(word);
}
template<class Real> math::Calculation Progress(const CameraCutTrack& track) {
    const auto timing = track.clock;
    if (!timing) return 0.0;
    const unsigned kind = timing->kind;
    if (kind == 0) {
        void* const world = *runtime.world;
        if (!world) return 0.0;
        void* const owner = runtime.distanceOwner(runtime.context, world);
        if (!owner) return 0.0;
        volatile float end = static_cast<float>(runtime.distanceEnd(runtime.context, owner));
        const auto start = runtime.distanceStart(runtime.context, owner);
        volatile float done = static_cast<float>(math::RoundCalculation<Real>(math::Calculation(end) - start));
        end = static_cast<float>(runtime.distanceLength(runtime.context, owner));
        const auto begin = runtime.distanceStart(runtime.context, owner);
        const auto length = math::RoundCalculation<Real>(math::Calculation(end) - begin);
        return math::RoundCalculation<Real>(math::Calculation(done) / length);
    }
    if (kind > 3 || !(track.duration > 0.0f)) return 0.0;
    const int ticks = *runtime.useGameClock ? *runtime.gameTicks : *runtime.realTicks;
    // Kind 2 calls 46e290, which reads precisely these same clock cells.
    // Its FILD/FMUL reply remains wide, just like the inlined other kinds.
    // Original readonly 0x890984: quarter millisecond tick scale.
    auto now = math::IntegerFloatProduct<Real>(ticks, 0.00025f);
    now = math::RoundCalculation<Real>(now - math::Calculation(track.start));
    now = math::RoundCalculation<Real>(now / math::Calculation(track.duration));
    return now > 1.0 ? 1.0 : now;
}
}
void SetCameraTrackRuntime(const CameraTrackRuntime& value) { runtime = value; }
math::Calculation CameraCutTrack::Progress() const {
    return math::WithPrecision([&]<class Real>() { return camera::Progress<Real>(*this); });
}
CameraCutRecord* CameraCutTrack::RecordAt(int index) const {
    const unsigned offset = static_cast<unsigned>(index) * static_cast<unsigned>(sizeof(CameraCutRecord));
    return reinterpret_cast<CameraCutRecord*>(reinterpret_cast<std::uintptr_t>(this) + sizeof(CameraCutTrack)
        + static_cast<std::intptr_t>(std::bit_cast<int>(offset)));
}
int CameraCutTrack::FindSegment(const volatile float& value) const {
    int index = static_cast<int>(count) - 1;
    while (index > 0) {
        const float key = RecordAt(index)->key;
        if (key <= value) return index;
        --index;
    }
    return index;
}
void CameraCutTrack::PublishKey(int index, float* output) const {
    const float key = index < 0 ? 0.0f : index >= count ? 1.0f : Quiet(RecordAt(index)->key);
    *reinterpret_cast<volatile Word*>(output) = std::bit_cast<unsigned>(key);
}
CameraCutRecord* CameraCutTrack::SampleSpan(const volatile CameraSpanOutputs& outputs) {
    volatile float rounded = static_cast<float>(Progress());
    if (!(rounded >= 0.0f && rounded <= 1.0f)) return nullptr;
    const int found = FindSegment(rounded);
    float* const place = outputs.place;
    if (place) *reinterpret_cast<volatile Word*>(place) = std::bit_cast<unsigned>(static_cast<float>(rounded));
    float* const key = outputs.key;
    if (key) PublishKey(found, key);
    float* const next = outputs.next;
    if (next) PublishKey(found + 1, next);
    const int last = static_cast<int>(count) - 1;
    const int lower = found > 0 ? found : 0;
    if (found != (last >= lower ? lower : last)) return nullptr;
    return RecordAt(found);
}
CameraCutRecord* CameraCutTrack::SampleArguments(CameraCutTrack* track, const volatile CameraSpanOutputs& outputs) {
    return track->SampleSpan(outputs);
}
int CameraCutTrack::FindSegmentArguments(const CameraCutTrack* track, const volatile float& value) {
    return track->FindSegment(value);
}
int NFS_THISCALL LastEntryAtOrBelow_46d2e0(void* track, float value) {
    return static_cast<CameraCutTrack*>(track)->FindSegment(value);
}
void* NFS_THISCALL FindSpanAt_47b150(void* track, float* key, float* next, float* place) {
    const CameraSpanOutputs outputs{key, next, place};
    return static_cast<CameraCutTrack*>(track)->SampleSpan(outputs);
}
} // namespace nfs::camera
namespace nfs::world {
math::Calculation NFS_THISCALL Progress_47b030(void* track) {
    return static_cast<camera::CameraCutTrack*>(track)->Progress();
}
}
NFS_BIND_CODE(0x0047b030, nfs::world::Progress_47b030);
NFS_DIAGNOSTIC_CODE(0x0047b030, nfs::world::Progress_47b030);
NFS_BIND_CODE(0x0046d2e0, nfs::camera::LastEntryAtOrBelow_46d2e0);
NFS_DIAGNOSTIC_CODE(0x0046d2e0, nfs::camera::LastEntryAtOrBelow_46d2e0);
NFS_BIND_CODE(0x0047b150, nfs::camera::FindSpanAt_47b150);
NFS_DIAGNOSTIC_CODE(0x0047b150, nfs::camera::FindSpanAt_47b150);
#endif
