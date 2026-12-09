#include "game/race/parameters/custom_race.h"
#include "game/math/vectors/vector_constants.h"
#include "game/race/parameters/collection_geometry.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
using GeometryWord = unsigned __attribute__((may_alias));
struct CustomHeadingRead {
    attrib::CollectionHandle handle;
    const CustomRace* race;
    RoutePointArguments* arguments;
    unsigned key;
    unsigned* words;
    bool armed;
};
void ReadCustomHeading(void* payload) {
    auto& read = *static_cast<CustomHeadingRead*>(payload);
    attrib::CollectionHandle::BindGameplay(&read.handle, read.key, 0, nullptr);
    // The native bias uses a second reversed-byte read after BindGameplay,
    // independently of the earlier count/index decision.
    const bool reversed =
        static_cast<const volatile CustomRace*>(read.race)->reversed != 0;
    read.armed = true;
    // This is the public index cell, reused as the raw F32 bias home.
    read.arguments->index = 0x43340000u;
    if (!reversed) read.arguments->index = 0u;
    const unsigned bias = read.arguments->index;
    CollectionGeometry::HeadingFromRotationEncoded(read.handle, read.words, bias);
    read.armed = false;
    read.handle.Release();
}
void ReleaseCustomHeading(void* payload) {
    auto& read = *static_cast<CustomHeadingRead*>(payload);
    if (read.armed) {
        read.armed = false;
        read.handle.Release();
    }
}
}  // namespace

void* CustomRace::ReadRoutePoint(unsigned index, unsigned* out) const {
    RoutePointArguments arguments{index, out};
    return ReadRoutePointBorrowed(this, &arguments);
}

void* CustomRace::ReadRoutePointBorrowed(
    const CustomRace* race, const RoutePointArguments* arguments) {
    unsigned index;
    unsigned* out;
    if (race->reversed != 0) {
        race->params.Refresh();
        const unsigned count = RaceParameters::CountRoutePointAttributes(
            race->params.attributes);
        // The actual input cells are read only after both vault loads and
        // the count callback. Native SUB/DEC wraps in the unsigned word.
        index = arguments->index;
        out = arguments->destination;
        index = count - index - 1u;
    } else {
        out = arguments->destination;
        index = arguments->index;
    }
    // Give the base query its own native two-word packet. Its destination
    // remains borrowed across its independent refresh/remap/release sequence.
    return RaceParameters::ReadRoutePointEntry(&race->params, index, out);
}

void* __attribute__((naked, noipa)) NFS_THISCALL
CustomRace::ReadRoutePointEntry(const CustomRace*, unsigned, unsigned*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $8"
        :: "i"(&CustomRace::ReadRoutePointBorrowed));
}

unsigned CustomRace::ReadRouteHeading(unsigned index, unsigned* out) const {
    RoutePointArguments arguments{index, out};
    return ReadRouteHeadingBorrowed(this, &arguments);
}

unsigned CustomRace::ReadRouteHeadingBorrowed(
    const CustomRace* race, RoutePointArguments* arguments) {
    unsigned index;
    if (static_cast<const volatile CustomRace*>(race)->reversed != 0) {
        race->params.Refresh();
        const unsigned count = RaceParameters::CountRoutePointAttributes(
            race->params.attributes);
        index = count - arguments->index - 1u;
    } else {
        // Unlike the base query, this branch performs no vault refresh.
        index = arguments->index;
    }
    unsigned words[3];
    words[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    const unsigned key = *static_cast<const unsigned*>(
        race->params.Attribute(0x34aae3fcu, static_cast<int>(index), 4));
    if (key != 0) {
        CustomHeadingRead read;
        read.race = race;
        read.arguments = arguments;
        read.key = key;
        read.words = words;
        read.armed = false;
        ::nfs::platform::RunWithRuntimeCleanup(
            ReadCustomHeading, ReleaseCustomHeading, &read);
    }
    // The public destination stays borrowed until after normal release.
    // Native reloads the third scratch word only after publishing word zero.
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

unsigned __attribute__((naked, noipa)) NFS_THISCALL
CustomRace::ReadRouteHeadingEntry(const CustomRace*, unsigned, unsigned*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $8"
        :: "i"(&CustomRace::ReadRouteHeadingBorrowed));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005fd680, nfs::race::CustomRace::ReadRoutePointEntry);
NFS_DIAGNOSTIC_CODE(0x005fd680, nfs::race::CustomRace::ReadRoutePointEntry);
NFS_BIND_CODE(0x005fd6f0, nfs::race::CustomRace::ReadRouteHeadingEntry);
NFS_DIAGNOSTIC_CODE(0x005fd6f0, nfs::race::CustomRace::ReadRouteHeadingEntry);
