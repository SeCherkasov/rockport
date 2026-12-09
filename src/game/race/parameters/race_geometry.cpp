#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/parameters/race_parameters.h"
#include "game/math/vectors/vector_constants.h"
#include "game/race/parameters/collection_geometry.h"
#include "game/race/events/route_math.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void ToViewSpace(const float* point, float* result, const void* view);
}
namespace nfs::world { void* FindByCode_722840(int code); }

namespace nfs::race {
namespace {
using GeometryWord = unsigned __attribute__((may_alias));
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct TripleRead {
    attrib::CollectionHandle handle;
    unsigned key;
    unsigned* words;
    bool heading;
    bool armed;
};
void ReleaseTripleHandle(void* payload) {
    auto& read = *static_cast<TripleRead*>(payload);
    if (read.armed) {
        read.armed = false;
        read.handle.Release();
    }
}
void ReadTripleThroughHandle(void* payload) {
    auto& read = *static_cast<TripleRead*>(payload);
    attrib::CollectionHandle::BindGameplay(&read.handle, read.key, 0, nullptr);
    read.armed = true;
    if (read.heading) {
        CollectionGeometry::HeadingFromRotationEncoded(read.handle, read.words, 0);
    } else {
        CollectionGeometry::RemapPosition(read.handle, read.words);
    }
    // The original state is -1 before its normal HandleRelease call.
    read.armed = false;
    read.handle.Release();
}
void ReadRoutePointThroughHandle(void* payload) {
    auto& read = *static_cast<TripleRead*>(payload);
    attrib::CollectionHandle::BindGameplay(&read.handle, read.key, 0, nullptr);
    read.armed = true;
    CollectionGeometry::RemapPosition(read.handle, read.words);
    read.armed = false;
    read.handle.Release();
}
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}
using RoutePoint = void NFS_THISCALL(void*, unsigned, float*);
RoutePoint* RoutePointMethod(const RaceParameters* parameters) {
    auto* table = *reinterpret_cast<unsigned char* const*>(parameters);
    return *reinterpret_cast<RoutePoint**>(table);
}
}

unsigned RaceParameters::ReadEndpointBorrowed(
    const RaceParameters* parameters, const GeometryOutputArguments* arguments,
    unsigned attributeKey, bool heading) {
    parameters->Refresh();
    unsigned words[3];
    words[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    const unsigned key = *static_cast<const unsigned*>(
        parameters->Attribute(attributeKey, 0, 4));
    if (key != 0) {
        TripleRead read;
        read.key = key;
        read.words = words;
        read.heading = heading;
        read.armed = false;
        ::nfs::platform::RunWithRuntimeCleanup(
            ReadTripleThroughHandle, ReleaseTripleHandle, &read);
    }
    // All four native endpoints consume their actual S4 only after release.
    // Their EAX is the third word, independently of an overlapping output.
    const volatile unsigned* const source = words;
    const unsigned first = source[0];
    unsigned* const out = arguments->destination;
    const unsigned second = source[1];
    volatile GeometryWord* const destination = out;
    destination[0] = first;
    const unsigned third = source[2];
    destination[1] = second;
    destination[2] = third;
    return third;
}

#define ENDPOINT_READER(Name, Key, Heading)                                    \
    unsigned RaceParameters::Name(unsigned* out) const {                       \
        GeometryOutputArguments arguments{out};                              \
        return ReadEndpointBorrowed(this, &arguments, Key, Heading);           \
    }                                                                        \
    unsigned __attribute__((naked, noipa)) NFS_THISCALL                        \
    RaceParameters::Name##Entry(const RaceParameters*, unsigned*) {            \
        __asm__ volatile(                                                    \
            "lea 4(%%esp),%%eax\n\tpush %1\n\tpush %2\n\t"                \
            "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"                   \
            "add $16,%%esp\n\tret $4"                                       \
            :: "i"(&RaceParameters::ReadEndpointBorrowed),                    \
               "i"(Heading), "i"(Key));                                      \
    }
ENDPOINT_READER(ReadStartPosition, 0xe43b2cccu, false)
ENDPOINT_READER(ReadStartHeading, 0xe43b2cccu, true)
ENDPOINT_READER(ReadFinishPosition, 0xb0a24adcu, false)
ENDPOINT_READER(ReadFinishHeading, 0xb0a24adcu, true)
#undef ENDPOINT_READER

void* RaceParameters::ReadRouteHeadingBorrowed(
    const RaceParameters* parameters, const RoutePointArguments* arguments) {
    parameters->Refresh();
    unsigned words[3];
    words[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    const unsigned index = arguments->index;
    const unsigned key = *static_cast<const unsigned*>(
        parameters->Attribute(0x34aae3fcu, static_cast<int>(index), 4));
    if (key != 0) {
        TripleRead read;
        read.key = key;
        read.words = words;
        read.heading = true;
        read.armed = false;
        ::nfs::platform::RunWithRuntimeCleanup(
            ReadTripleThroughHandle, ReleaseTripleHandle, &read);
    }
    const volatile unsigned* const source = words;
    const unsigned first = source[0];
    unsigned* const out = arguments->destination;
    const unsigned second = source[1];
    volatile GeometryWord* const destination = out;
    destination[0] = first;
    const unsigned third = source[2];
    destination[1] = second;
    destination[2] = third;
    return out;
}
void* RaceParameters::ReadRoutePoint(unsigned index, unsigned* out) const {
    RoutePointArguments arguments{index, out};
    return ReadRoutePointBorrowed(this, &arguments);
}
void* RaceParameters::ReadRoutePointBorrowed(
    const RaceParameters* parameters, const RoutePointArguments* arguments) {
    parameters->Refresh();
    unsigned words[3];
    words[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    // Native S4 is consumed after refresh and the initial default words.
    const unsigned index = arguments->index;
    const unsigned key = *static_cast<const unsigned*>(
        parameters->Attribute(0x34aae3fcu, static_cast<int>(index), 4));
    if (key != 0) {
        TripleRead read;
        read.key = key;
        read.words = words;
        read.heading = false;
        read.armed = false;
        ::nfs::platform::RunWithRuntimeCleanup(
            ReadRoutePointThroughHandle, ReleaseTripleHandle, &read);
    }
    // Native S8 is read after remap and normal handle release. Retain the
    // pointer even when the output overlaps either borrowed input word.
    const volatile unsigned* const source = words;
    const unsigned first = source[0];
    unsigned* const out = arguments->destination;
    const unsigned second = source[1];
    volatile GeometryWord* const destination = out;
    destination[0] = first;
    const unsigned third = source[2];
    destination[1] = second;
    destination[2] = third;
    return out;
}
void* __attribute__((naked, noipa)) NFS_THISCALL
RaceParameters::ReadRoutePointEntry(const RaceParameters*, unsigned, unsigned*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $8"
        :: "i"(&RaceParameters::ReadRoutePointBorrowed));
}
void* RaceParameters::ReadRouteHeading(unsigned index, unsigned* out) const {
    RoutePointArguments arguments{index, out};
    return ReadRouteHeadingBorrowed(this, &arguments);
}
void* __attribute__((naked, noipa)) NFS_THISCALL
RaceParameters::ReadRouteHeadingEntry(const RaceParameters*, unsigned, unsigned*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $8"
        :: "i"(&RaceParameters::ReadRouteHeadingBorrowed));
}

void RaceParameters::BoundingBox(float* low, float* high) const {
    const PackedRaceRecord* const packed = record;
    if (packed != nullptr) {
        const float scale = Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
        low[0] = RouteSpan(packed->boundsLowFirst,scale);
        low[1] = RouteSpan(record->boundsLowSecond,scale);
        high[0] = RouteSpan(record->boundsHighFirst,scale);
        high[1] = RouteSpan(record->boundsHighSecond,scale);
        return;
    }
    Refresh();
    float point[4];
    unsigned words[3];
    ReadStartPosition(words);
    __builtin_memcpy(point, words, 12);
    float lowPair[2];
    float highPair[2];
    lowPair[0] = point[2];
    highPair[0] = point[2];
    lowPair[1] = -point[0];
    highPair[1] = -point[0];
    if (Read<unsigned>(0xb0a24adcu) != 0) {
        ReadFinishPosition(words);
        __builtin_memcpy(point, words, 12);
        if (point[2] < lowPair[0]) { lowPair[0] = point[2]; }
        if (highPair[0] < point[2]) { highPair[0] = point[2]; }
        const float away = -point[0];
        if (away < lowPair[1]) { lowPair[1] = away; }
        if (highPair[1] < away) { highPair[1] = away; }
    }
    for (unsigned index = 0;; ++index) {
        Refresh();
        if (index >= CountRoutePointAttributes(attributes)) { break; }
        // Derived race settings retain their virtual route-point provider.
        RoutePointMethod(this)(const_cast<RaceParameters*>(this), index, point);
        if (point[2] < lowPair[0]) { lowPair[0] = point[2]; }
        if (highPair[0] < point[2]) { highPair[0] = point[2]; }
        const float away = -point[0];
        if (away < lowPair[1]) { lowPair[1] = away; }
        if (highPair[1] < away) { highPair[1] = away; }
    }
    void* const info = ::nfs::world::FindByCode_722840(0x7d0);
    float lowOut[2];
    float highOut[2];
    ::nfs::math::ToViewSpace(lowPair, lowOut, info);
    ::nfs::math::ToViewSpace(highPair, highOut, info);
    low[0] = lowOut[0];
    low[1] = lowOut[1];
    high[0] = highOut[0];
    high[1] = highOut[1];
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005fb150, nfs::race::RaceParameters::ReadRoutePointEntry);
NFS_DIAGNOSTIC_CODE(0x005fb150, nfs::race::RaceParameters::ReadRoutePointEntry);
NFS_BIND_CODE(0x005fad10, nfs::race::RaceParameters::ReadStartPositionEntry);
NFS_DIAGNOSTIC_CODE(0x005fad10, nfs::race::RaceParameters::ReadStartPositionEntry);
NFS_BIND_CODE(0x005fae00, nfs::race::RaceParameters::ReadStartHeadingEntry);
NFS_DIAGNOSTIC_CODE(0x005fae00, nfs::race::RaceParameters::ReadStartHeadingEntry);
NFS_BIND_CODE(0x005faf70, nfs::race::RaceParameters::ReadFinishPositionEntry);
NFS_DIAGNOSTIC_CODE(0x005faf70, nfs::race::RaceParameters::ReadFinishPositionEntry);
NFS_BIND_CODE(0x005fb060, nfs::race::RaceParameters::ReadFinishHeadingEntry);
NFS_DIAGNOSTIC_CODE(0x005fb060, nfs::race::RaceParameters::ReadFinishHeadingEntry);
NFS_BIND_CODE(0x005fb240, nfs::race::RaceParameters::ReadRouteHeadingEntry);
NFS_DIAGNOSTIC_CODE(0x005fb240, nfs::race::RaceParameters::ReadRouteHeadingEntry);
