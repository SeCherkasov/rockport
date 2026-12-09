#include "game/world/roads/road_segment_profiles.h"
#include "game/world/roads/road_profile_queries.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::world {
namespace {
using RawHalf = unsigned short __attribute__((may_alias));
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile RawHalf*>(address);
}

} // namespace

namespace {
const unsigned char* ProfileNodes(void*) {return reinterpret_cast<const unsigned char*>(VolatileRoadNetwork().nodes);}
const unsigned char* ProfileSegments(void*) {return reinterpret_cast<const unsigned char*>(VolatileRoadNetwork().segments);}
const unsigned char* ProfileRecords(void*) {return reinterpret_cast<const unsigned char*>(VolatileRoadNetwork().profiles);}
float ProfileScale(void*) {return Global<float>(NFS_AT(roadLaneProfileScale));}
float LengthScale(void*) {return Global<float>(NFS_AT(roadSegmentLengthScale));}
}
RoadProfileSource LegacyRoadProfiles() {
    return {{nullptr,ProfileNodes,ProfileSegments},ProfileRecords,
            reinterpret_cast<RoadLaneProfile*>(NFS_AT(defaultRoadLaneProfile)),ProfileScale,LengthScale};
}

unsigned char NFS_STDCALL RoadSegmentProfiles::Resolve(
    const void* segment, RoadLaneProfile** output) {
    return ResolveRoadProfiles(LegacyRoadProfiles(),segment,output);
}

__attribute__((noipa)) long double NFS_STDCALL
RoadSegmentProfiles::InterpolateArguments(volatile ArgumentWord* words) {
    RoadLaneProfile* ends[2];
    Resolve(reinterpret_cast<const void*>(words[0]), ends);
    const unsigned lane = words[1];
    const int first = ends[0]->PackedUpper(lane);
    const int second = ends[1]->PackedUpper(lane);
    long double value;
    // The first formal is native integer scratch; amount remains a borrowed
    // F32 memory operand until the final multiply. No F32 intermediate store.
    asm volatile(
        "movl %[first], (%[words])\n\t"
        "fildl (%[words])\n\t"
        "movl %[second], (%[words])\n\t"
        "fmuls %[scale]\n\t"
        "fildl (%[words])\n\t"
        "fmuls %[scale]\n\t"
        "fsub %%st(1), %%st\n\t"
        "fmuls 8(%[words])\n\t"
        "faddp %%st, %%st(1)"
        : "=t"(value)
        : [words] "c"(words), [first] "a"(first), [second] "d"(second),
          [scale] "m"(Global<float>(NFS_AT(roadLaneProfileScale)))
        : "memory", "st(1)");
    return value;
}

__attribute__((noipa)) long double NFS_STDCALL
RoadSegmentProfiles::LengthArguments(volatile ArgumentWord* words) {
    const unsigned index = words[0];
    const unsigned segments = ::nfs::world::VolatileRoadNetwork().segments;
    words[0] = Half(segments + index * 0x16u + 4u);
    long double value;
    asm volatile("fildl %[integer]\n\tfmuls %[scale]"
        : "=t"(value)
        : [integer] "m"(words[0]),
          [scale] "m"(Global<float>(NFS_AT(roadSegmentLengthScale)))
        : "memory");
    return value;
}

// Borrow the physical original argument record, including native scratch.
__attribute__((naked)) long double NFS_STDCALL
RoadSegmentProfiles::InterpolateUpper(const void*, int, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp, 4\n\tret $12"
        : : [body] "i"(&InterpolateArguments));
}
__attribute__((naked)) long double NFS_STDCALL
RoadSegmentProfiles::SegmentLength(int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp, 4\n\tret $4"
        : : [body] "i"(&LengthArguments));
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeRoadLaneProfileScale() {
    NFS_OBJ(roadLaneProfileScale) = std::bit_cast<float>(0x3c480640u);
}

void InitializeRoadSegmentLengthScale() {
    NFS_OBJ(roadSegmentLengthScale) = std::bit_cast<float>(0x3c7a00fau);
}

} // namespace nfs::world
NFS_BIND_CODE(0x00765450, nfs::world::RoadSegmentProfiles::Resolve);
NFS_DIAGNOSTIC_CODE(0x00765450, nfs::world::RoadSegmentProfiles::Resolve);
NFS_BIND_CODE(0x0076d900, nfs::world::RoadSegmentProfiles::InterpolateUpper);
NFS_DIAGNOSTIC_CODE(0x0076d900, nfs::world::RoadSegmentProfiles::InterpolateUpper);
NFS_BIND_CODE(0x0076dea0, nfs::world::RoadSegmentProfiles::SegmentLength);
NFS_DIAGNOSTIC_CODE(0x0076dea0, nfs::world::RoadSegmentProfiles::SegmentLength);

NFS_BIND_CODE(0x0088d520, nfs::world::InitializeRoadLaneProfileScale);
NFS_DIAGNOSTIC_CODE(0x0088d520, nfs::world::InitializeRoadLaneProfileScale);
NFS_BIND_CODE(0x0088d560, nfs::world::InitializeRoadSegmentLengthScale);
NFS_DIAGNOSTIC_CODE(0x0088d560, nfs::world::InitializeRoadSegmentLengthScale);
