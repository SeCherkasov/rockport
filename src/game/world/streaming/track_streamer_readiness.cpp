#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/file/archives/resource_file.h"
#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/world/streaming/track_streaming_prediction.h"
#include "game/world/streaming/track_streaming_parameters.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


namespace nfs::math {
float NFS_THISCALL DistanceOutside_7247e0(void*, const float*, float);
}
namespace nfs::world {
long double FrameBudget_65c770();
int IsLODScenerySectionNumber(int identifier);

namespace {
const volatile TrackStreamer& Fields(const TrackStreamer& owner) { return owner; }
TrackStreamer& GlobalStreamer() {
    return ::nfs::world::TrackStreamer::Current();
}
const volatile float& Scalar(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

bool MotionTooFast(const TrackStreamingMotion& motion) {
    unsigned short status;
    const auto& velocity = reinterpret_cast<const volatile TrackStreamingMotion&>(motion);
    const volatile auto& parameters = TrackStreamingParameters::Current();
    // Keep both products, sum and square root wide until the native FCOMP.
    __asm__ volatile(
        "flds %[x]\n\tflds %[y]\n\tfld %%st(1)\n\t"
        "fmulp %%st, %%st(2)\n\tfld %%st(0)\n\tfmul %%st(1), %%st\n\t"
        "faddp %%st, %%st(2)\n\tfxch %%st(1)\n\tfsqrt\n\tfstp %%st(1)\n\t"
        "fcomps %[limit]\n\tfnstsw %%ax"
        : "=a"(status)
        : [x] "m"(velocity.velocity[0]), [y] "m"(velocity.velocity[1]),
          [limit] "m"(parameters.motionSpeedLimit)
        : "st", "st(1)", "st(2)");
    return (status & 0x4100u) == 0u;
}

struct ProbeScratch { float ahead[2]; float near; float closest; };
void BuildProbe(const TrackStreamingMotion& motion, ProbeScratch& scratch) {
    const volatile auto& fields = motion;
    float step[2];
    __asm__ volatile(
        "flds %[x]\n\tfmuls %[dt]\n\tfstps %[sx]\n\t"
        "flds %[y]\n\tfmuls %[dt]\n\tfstps %[sy]\n\t"
        "flds %[sx]\n\tfadds %[px]\n\tfstps %[ax]\n\t"
        "flds %[sy]\n\tfadds %[py]\n\tfstps %[ay]"
        : [sx] "=m"(step[0]), [sy] "=m"(step[1]),
          [ax] "=m"(scratch.ahead[0]), [ay] "=m"(scratch.ahead[1])
        : [x] "m"(fields.velocity[0]), [y] "m"(fields.velocity[1]),
          [px] "m"(fields.position[0]), [py] "m"(fields.position[1]),
          [dt] "m"(Scalar(NFS_AT(earlySharedFloat0p01)))
        : "st", "memory");
}

// The second distance remains ST0-wide through extrapolation and comparison;
// only the first distance and a selected new minimum are rounded to F32.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void FoldProbe(void* measured, const float* from, ProbeScratch& scratch) {
    auto* packet = &scratch;
    __asm__ volatile(
        "pushl $0x4479c000\n\tpushl %%esi\n\tmovl %%edi, %%ecx\n\t"
        "call %P[distance]\n\tpushl $0x4479c000\n\tfstps 8(%%ebx)\n\t"
        "pushl %%ebx\n\tmovl %%edi, %%ecx\n\t"
        "call %P[distance]\n\tfsubrs 8(%%ebx)\n\t"
        "fmuls %[scale]\n\tfmuls %[horizon]\n\tfsubrs 8(%%ebx)\n\t"
        "fcoms 12(%%ebx)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 1f\n\t"
        "fstps 12(%%ebx)\n\tjmp 2f\n1:\tfstp %%st(0)\n2:"
        : "+b"(packet), "+D"(measured), "+S"(from)
        : [distance] "i"(&::nfs::math::DistanceOutside_7247e0),
          [scale] "m"(Scalar(NFS_AT(earlySharedFloatHundred))),
          [horizon] "m"(Scalar(NFS_AT(sharedFloat0p2)))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

bool PublishLoadingBar(const float& closest) {
    unsigned short status;
    __asm__ volatile("flds %[value]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(closest),
          [limit] "m"(Scalar(NFS_AT(rdata_008B27CC))) : "st");
    const unsigned char close = __builtin_parity((status >> 8u) & 5u) != 0;
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009AE35C)) = close;
    return close != 0;
}
} // namespace

bool TrackStreamingReadiness::HasCompleted() const {
    const auto& fields = Fields(owner_);
    if (fields.field_188 != 0u) return false;
    const unsigned completed = fields.field_28;
    const unsigned retiring = static_cast<unsigned>(fields.field_24);
    const int requested = fields.field_2c0;
    return __builtin_bit_cast(int, completed + retiring) >= requested;
}

bool TrackStreamingReadiness::IsBusy() {
    const bool busy = !HasCompleted();
    if (busy) return true;
    while (!HasCompleted()) {
        file::ResourceLoading::Service();
        (void)FrameBudget_65c770();
        AdvanceTrackLoading(&owner_);
        (void)FrameBudget_65c770();
    }
    return busy;
}

void TrackStreamingReadiness::SwitchToCurrentZones() {
    short zones[2];
    if (DetermineTrackStreamingZones(&owner_, zones) != 0)
        SwitchTrackStreamingZones(&owner_, zones);
}
void TrackStreamingReadiness::Refresh() {
    auto& fields = static_cast<volatile TrackStreamer&>(owner_);
    fields.field_2b0 = 1;
    fields.field_e4 = 0xffffffffu;
    fields.field_148 = 0xffffffffu;
    if (fields.field_2b1 == 0 && fields.field_838 != 0) SwitchToCurrentZones();
}
void TrackStreamingReadiness::RefreshGlobal() {
    auto& owner = GlobalStreamer();
    auto& fields = static_cast<volatile TrackStreamer&>(owner);
    fields.field_e4 = 0xffffffffu;
    fields.field_148 = 0xffffffffu;
    const unsigned char loading = fields.field_2b1;
    fields.field_2b0 = 1;
    if (loading == 0 && fields.field_838 != 0)
        TrackStreamingReadiness(owner).SwitchToCurrentZones();
}

bool TrackStreamingReadiness::NeedsLoadingBar() {
    ProbeScratch scratch;
    scratch.closest = 999.0f;
    auto* motion = reinterpret_cast<TrackStreamingMotion*>(
        reinterpret_cast<unsigned char*>(&owner_) + 0xc0);
    for (unsigned pass = 0; pass < 2; ++pass, ++motion) {
        if (!IsBusy()) break;
        if (Fields(owner_).field_193 != 0 && IsBusy()) break;
        const volatile auto& query = *motion;
        if (query.active == 0 || query.alternateActive == 0 || MotionTooFast(*motion)) break;
        void* const volatile* cursor = Fields(owner_).field_2c4;
        for (unsigned index = 0;; ++index, ++cursor) {
            const int count = Fields(owner_).field_2c0;
            // Retain the accepted malformed-queue boundary, not a new policy.
            if (!TrackLiveCountValid(count)) {
                *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009AE35C)) = 0;
                return false;
            }
            if (__builtin_bit_cast(int, index) >= count) break;
            auto* section = static_cast<TrackStreamerSectionPrefix*>(*cursor);
            const volatile auto& fields = *section;
            void* const measured = fields.scenery_section;
            if (measured == nullptr) continue;
            const int id = fields.identifier;
            const signed char letter = static_cast<signed char>(id / 100 + 0x40);
            if (letter < 0x41 || letter > 0x54) continue;
            const int number = id % 100;
            const bool named = number >= 1 &&
                number < *reinterpret_cast<const volatile int*>(NFS_AT(data_00903164));
            if (!named && static_cast<unsigned char>(IsLODScenerySectionNumber(id)) == 0) continue;
            if (fields.state == 4u) continue;
            BuildProbe(*motion, scratch);
            FoldProbe(measured, motion->position, scratch);
        }
    }
    return PublishLoadingBar(scratch.closest);
}

unsigned NFS_THISCALL TrackStreamer::IsLoadPending(TrackStreamer* streamer) {
    if (Fields(*streamer).field_193 == 0) return 0u;
    return TrackStreamingReadiness(*streamer).IsBusy() ? 1u : 0u;
}

bool NFS_THISCALL TrackLoadingInProgress(void* owner) {
    return TrackStreamingReadiness(*static_cast<TrackStreamer*>(owner)).IsBusy();
}
bool NFS_THISCALL TrackNeedsLoadingBar(void* owner) {
    return TrackStreamingReadiness(*static_cast<TrackStreamer*>(owner)).NeedsLoadingBar();
}
void NFS_THISCALL RefreshTrackLoading(void* owner) {
    TrackStreamingReadiness(*static_cast<TrackStreamer*>(owner)).Refresh();
}
void RefreshWorldTrackLoading() { TrackStreamingReadiness::RefreshGlobal(); }
} // namespace nfs::world

NFS_BIND_CODE(0x005dbd20, nfs::world::TrackStreamer::IsLoadPending);
NFS_DIAGNOSTIC_CODE(0x005dbd20, nfs::world::TrackStreamer::IsLoadPending);
NFS_BIND_CODE(0x007303d0, nfs::world::TrackLoadingInProgress);
NFS_DIAGNOSTIC_CODE(0x007303d0, nfs::world::TrackLoadingInProgress);
NFS_BIND_CODE(0x00730d20, nfs::world::TrackNeedsLoadingBar);
NFS_DIAGNOSTIC_CODE(0x00730d20, nfs::world::TrackNeedsLoadingBar);
NFS_BIND_CODE(0x00731160, nfs::world::RefreshTrackLoading);
NFS_DIAGNOSTIC_CODE(0x00731160, nfs::world::RefreshTrackLoading);
NFS_BIND_CODE(0x00731750, nfs::world::RefreshWorldTrackLoading);
NFS_DIAGNOSTIC_CODE(0x00731750, nfs::world::RefreshWorldTrackLoading);
