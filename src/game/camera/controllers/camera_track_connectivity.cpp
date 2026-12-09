#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
// Accepted prepareview entry; signed indices carry the same raw DWORDs.
bool EntriesMatch_46d0a0(const void*, int, const void*, int);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
int ClampIndex(int index, int last) {
    const int lowered = index > 0 ? index : 0;
    return last >= lowered ? lowered : last;
}
int Advance(int index, int step) {
    return __builtin_bit_cast(int, static_cast<unsigned>(index) +
                                  static_cast<unsigned>(step));
}
const CameraCutRecord* EntryAt(const CameraCutTrack* track, int index) {
    return reinterpret_cast<const CameraCutRecord*>(
        reinterpret_cast<unsigned>(track) + 0x28u + static_cast<unsigned>(index) * 0x84u);
}
bool GapWithin(const volatile float& first, const volatile float& second) {
    unsigned short status;
    // Memory inputs avoid quieting or rounding an endpoint through a C++
    // by-value float. Unordered gaps are retained and count as within.
    asm volatile("flds %[first]\n\tfsubs %[second]\n\tfcoms %[zero]\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\tfchs\n\t1:\n\t"
        "fcomps %[tolerance]\n\tfnstsw %%ax"
        : "=&a"(status)
        : [first] "m"(first), [second] "m"(second),
          [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero))),
          [tolerance] "m"(Global<const volatile float>(NFS_AT(earlySharedFloat0p001)))
        : "cc", "memory", "st");
    return (status & 0x4100u) != 0;
}
__attribute__((noipa)) long double WalkIncoming(CameraJoinedWalkArguments* incoming) {
    return CameraJoinedTrackWalk::Evaluate(*incoming);
}
} // namespace

const volatile float& CameraTrackSide::Coordinate(unsigned offset) const {
    return *reinterpret_cast<const volatile float*>(
        reinterpret_cast<unsigned>(record) + offset + side * 4u);
}

bool CameraTrackSide::Joins(const CameraTrackSide& other) const {
    if (!GapWithin(Coordinate(0x14), other.Coordinate(0x14))) return false;
    if (!GapWithin(Coordinate(0x4c), other.Coordinate(0x4c))) return false;
    if (!GapWithin(Coordinate(0x54), other.Coordinate(0x54))) return false;
    return EntriesMatch_46d0a0(record, __builtin_bit_cast(int, side),
                             other.record, __builtin_bit_cast(int, other.side));
}

bool CameraJoinedTrackWalk::CaptureDirection(CameraJoinedWalkArguments& incoming) {
    const unsigned subject = incoming.subjectOrRate;
    const auto* rate = reinterpret_cast<const volatile float*>(subject + 0x70u);
    unsigned short status;
    // FST (not raw MOV) deliberately publishes the native F32 scratch into
    // the original pointer cell, before any original track/distance read.
    asm volatile("flds %[rate]\n\tfsts %[scratch]\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax"
        : "=&a"(status), [scratch] "=m"(incoming.subjectOrRate)
        : [rate] "m"(*rate),
          [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero)))
        : "memory", "st");
    return (status & 0x100u) == 0;
}

void CameraJoinedTrackWalk::VisitNeighbours(
    int start, const volatile unsigned& actualAnchor) const {
    int at = Advance(start, step);
    const CameraCutRecord* cursor = EntryAt(track, at);
    while (at == ClampIndex(at, last)) {
        const unsigned active = *reinterpret_cast<const volatile unsigned char*>(cursor);
        if (active == 0) break;
        // Side callbacks may rewrite the original distance/anchor cell.
        const auto* const anchor = reinterpret_cast<const CameraCutRecord*>(actualAnchor);
        if (!CameraTrackSide{anchor, side}.Joins({cursor, side ^ 1u})) break;
        at = Advance(at, step);
        cursor = reinterpret_cast<const CameraCutRecord*>(
            reinterpret_cast<unsigned>(cursor) + static_cast<unsigned>(step) * 0x84u);
    }
}

long double CameraJoinedTrackWalk::FinishRate(const volatile unsigned& actualRate) {
    long double answer;
    unsigned short status;
    // The fourth original cell remains authoritative after all side calls.
    // Native performs two separate reads for the absolute-value test, and
    // reads it once more as the FDIV memory operand; quotient stays wide.
    asm volatile("flds %[big]\n\tflds %[rate]\n\tfcomps %[zero]\n\t"
        "flds %[rate]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "fchs\n\t1:\n\tfcomps %[epsilon]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnz 2f\n\tfstp %%st(0)\n\t"
        "flds %[zero]\n\tfdivs %[rate]\n\tflds %[zero]\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
        "jnz 2f\n\tfstp %%st(0)\n\tflds %[zero]\n\t2:"
        : "=t"(answer), "=&a"(status)
        : [rate] "m"(actualRate),
          [big] "m"(Global<const volatile float>(NFS_AT(sharedMillisecondsPerSecond))),
          [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero))),
          [epsilon] "m"(Global<const volatile float>(NFS_AT(sharedGeometryEpsilon)))
        : "memory", "cc", "st(1)");
    return answer;
}

long double CameraJoinedTrackWalk::Evaluate(CameraJoinedWalkArguments& incoming) {
    const bool forward = CaptureDirection(incoming);
    CameraJoinedTrackWalk walk;
    walk.step = forward ? 1 : -1;
    walk.side = forward ? 1u : 0u;
    const unsigned distanceBits = incoming.distanceOrAnchor;
    walk.track = incoming.track;
    volatile float searchDistance;
    // Native passes a raw copied DWORD to FindSegment's private formal.
    // Do not replace this with an eager float-by-value copy or source alias.
    asm volatile("movl %[bits],%[scratch]"
        : [scratch] "=m"(searchDistance) : [bits] "r"(distanceBits) : "memory");
    const int index = CameraCutTrack::FindSegmentArguments(walk.track, searchDistance);
    walk.last = static_cast<int>(walk.track->count) - 1;
    // The original third formal becomes the raw anchor (or zero), and
    // remains live across every side callback in the neighbour walk.
    incoming.distanceOrAnchor = index == ClampIndex(index, walk.last)
        ? reinterpret_cast<unsigned>(EntryAt(walk.track, index)) : 0u;
    walk.VisitNeighbours(index, incoming.distanceOrAnchor);
    return FinishRate(incoming.subjectOrRate);
}

bool CameraTrackSidesJoined(const void* first, unsigned firstSide,
                            const void* second, unsigned secondSide) {
    return CameraTrackSide{first, firstSide}.Joins({second, secondSide});
}

__attribute__((naked)) long double WalkCameraJoinedTrack(CameraCutTrack*, void*, unsigned, void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tcall %P[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret"
        : : [body] "i"(&WalkIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00477ee0, nfs::camera::CameraTrackSidesJoined);
NFS_DIAGNOSTIC_CODE(0x00477ee0, nfs::camera::CameraTrackSidesJoined);
NFS_BIND_CODE(0x004789c0, nfs::camera::WalkCameraJoinedTrack);
NFS_DIAGNOSTIC_CODE(0x004789c0, nfs::camera::WalkCameraJoinedTrack);

#endif
