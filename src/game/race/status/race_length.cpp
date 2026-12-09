#include "game/race/events/checkpoint_path.h"
#include "game/race/events/route_math.h"
#include "game/race/objects/gameplay_object.h"
#include "game/world/roads/road_network_publication.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/status/race_status.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// 0x005FEF30: thiscall, no stack arguments, semantic void result.
// Two eighteen-element sample arrays feed the segment provider. Each writer
// touches only three words of a sixteen-byte sample. The navigation scratch
// is 0x2E8 bytes; its constructor/destructor remain explicit around node work.
// The accepted implementation does not reproduce the native MSVC EH frame.

namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void* self);
void NFS_THISCALL Destructor_76e220(void* self);
}  // namespace nfs::sweep13



namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00788890 -- thiscall on the global at 0x009B38B4, nothing on the stack,
// bare `ret`. Ours: ai/destroywithlist.cpp.
using OpenFn = void NFS_THISCALL(void* self);

// 0x0077BBA0 -- thiscall, three stack words, `ret 0xc`. Ours as
// nfs::world::WRoadNav_IncNavPosition, so the call goes by address; the three
// words are a float, a pointer and a float, spelled as bits here.
using TurnFn = void NFS_THISCALL(void* self, unsigned first, unsigned second,
                                 unsigned third);

// The first two slots of the description's own vtable: thiscall, two stack
// words each.
using SlotFn = void NFS_THISCALL(void* self, int index, unsigned* out);

// One array element. The writers fill three words; the stride is the
// original's 0x10.
struct RouteSample {
    unsigned triple[3];
    unsigned unk_0c;
};
static_assert(sizeof(RouteSample) == 0x10);

// Eighteen of each fit the frame, and the `rep stos` of 0x12 words at
// self+0x443C says the same.
constexpr unsigned kCapacity = 18u;

constexpr auto kRunning = NFS_DATA_LOCATION(bss_009B3829);

constexpr unsigned kNumLaps = 0x0ebdc165u;    // `NumLaps`
constexpr unsigned kNodeFlagKey = 0x1bb16f14u;  // no name in the dictionary

constexpr unsigned kOne = 0x3f800000u;

// Only fields directly used by this operation are modeled. Unknown state
// retains physical names; the signed road-row index is reloaded after each turn.
struct NavigationScratch {
    unsigned char unk_00[0x50];
    unsigned char unk_50;
    unsigned char unk_51[3];
    unsigned char unk_54;
    unsigned char unk_55[0x23];
    unsigned unk_78;
    unsigned char unk_7c[0x10];
    unsigned char unk_8c;
    unsigned char unk_8d;
    short rowIndex;
    unsigned char unk_90[0x258];
};
static_assert(sizeof(NavigationScratch) == 0x2e8);
static_assert(offsetof(NavigationScratch, unk_50) == 0x50);
static_assert(offsetof(NavigationScratch, unk_54) == 0x54);
static_assert(offsetof(NavigationScratch, unk_78) == 0x78);
static_assert(offsetof(NavigationScratch, unk_8c) == 0x8c);
static_assert(offsetof(NavigationScratch, rowIndex) == 0x8e);

// The count at 0x005FF0E9..0x005FF145, whichever of the two places it comes
// from.
int ResolveLapCount(RaceParameters& description) {
    const PackedRaceRecord* const direct = description.record;
    if (direct != nullptr) {
        return direct->lapCount;
    }

    attrib::GameplayVault* const pending_first = description.firstPending;
    if (pending_first != nullptr && pending_first->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            pending_first);
    }
    attrib::GameplayVault* const pending_second = description.secondPending;
    if (pending_second != nullptr && pending_second->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            pending_second);
    }

    void* laps = ::nfs::attrib::GetValuePtr(description.attributes, kNumLaps, 0);
    if (laps == nullptr) {
        laps = ::nfs::attrib::DefaultValuePtr(4);
    }
    return At<int>(laps, 0x00);
}

}  // namespace

struct RaceStatus::RouteLengthScratch {
    int count;
    RouteSample positions[kCapacity];
    RouteSample headings[kCapacity];
    NavigationScratch navigation;
};

void RaceStatus::ResetRouteLength() {
    field_4504 = 0;
    ::nfs::StoreWord(&lengths.total, 0u, 0u);
    ::nfs::StoreWord(&lengths.excludingLast, 0u, 0u);
    ::nfs::StoreWord(&lengths.excludingFirst, 0u, 0u);
    ::nfs::FillWords(lengths.segments, 0u, 0x12u);
    field_4549 = 0;

    ::nfs::CodeAt<OpenFn>(0x00788890u)(reinterpret_cast<void*>(::nfs::world::PublishedRoadNetwork().bookkeeping));
}

void RaceStatus::CaptureRouteSamples(
    RaceParameters& description, RouteLengthScratch& route) {
    const int inner = static_cast<int>(description.RoutePointCount());
    const int count = inner + 2;
    route.count = count;
    RouteSample* const first = route.positions;
    RouteSample* const second = route.headings;

    description.ReadStartPosition(first[0].triple);
    description.ReadStartHeading(second[0].triple);
    description.ReadFinishPosition(first[count - 1].triple);
    description.ReadFinishHeading(second[count - 1].triple);

    if (inner > 0) {
        void** const table = *reinterpret_cast<void***>(&description);
        SlotFn* const fill_first = reinterpret_cast<SlotFn*>(table[0]);
        SlotFn* const fill_second = reinterpret_cast<SlotFn*>(table[1]);
        for (int index = 0; index < inner; ++index) {
            fill_first(&description, index, first[index + 1].triple);
            fill_second(&description, index, second[index + 1].triple);
        }
    }
}

void RaceStatus::MeasureRouteSegments(
    RaceParameters& description, const RouteLengthScratch& route) {
    const int count = route.count;
    float runningTotal = 0.0f;
    const unsigned char closedRoute = description.ClosedRoute();
    const int segmentCount = (closedRoute != 0) ? count : (count - 1);

    for (int index = 0; index < segmentCount; ++index) {
        const int wrapped = index % (count - 1) + 1;
        const float segmentLength = RaceCheckpointPath::Measure(
            this, route.positions, route.headings, index, wrapped);
        // `fst DWORD PTR [ebx]` at 0x005FF087 writes the entry without
        // popping; the add that follows uses the same value.
        lengths.segments[static_cast<unsigned>(index)] = segmentLength;
        volatile float roundedTotal = RouteStoredSum(segmentLength, runningTotal);
        runningTotal = roundedTotal;
    }

    if (closedRoute == 0) {
        // The three plain `mov`s at 0x005FF0AD, and they are word copies: the
        // same fields are floats everywhere else.
        unsigned bits;
        __builtin_memcpy(&bits, &runningTotal, sizeof bits);
        ::nfs::StoreWord(&lengths.total, 0u, bits);
        ::nfs::StoreWord(&lengths.excludingLast, 0u, bits);
        ::nfs::StoreWord(&lengths.excludingFirst, 0u, bits);
    } else {
        volatile float roundedExcludingFirst = RouteStoredDifference(runningTotal, lengths.segments[0]);
        lengths.excludingFirst = roundedExcludingFirst;

        volatile float roundedExcludingLast = RouteStoredDifference(runningTotal, lengths.segments[static_cast<unsigned>(count - 1)]);
        lengths.excludingLast = roundedExcludingLast;

        const int additionalLaps = ResolveLapCount(description) - 1;
        volatile float roundedRaceTotal = RouteRaceTotal(additionalLaps, lengths.excludingFirst, lengths.excludingLast);
        lengths.total = roundedRaceTotal;
    }
}

void RaceStatus::MarkRouteRoads(RouteLengthScratch& route) {
    NavigationScratch* const object = &route.navigation;
    const int count = route.count;
    ::nfs::sweep13::Constructor_77b9e0(object);

    object->unk_54 = 1;
    object->unk_78 = 2;
    ::nfs::world::WRoadNav::SetPathPolicy(
        reinterpret_cast<::nfs::world::WRoadNav*>(object), 6);

    ::nfs::world::WRoadNav::InitializeAtPoint(
        reinterpret_cast<::nfs::world::WRoadNav*>(object),
        reinterpret_cast<unsigned>(&route.positions[count - 1]),
        reinterpret_cast<unsigned>(&route.headings[count - 1]), 1, kOne);

    if (object->unk_50 != 0) {
        for (int turn = 0; turn < 100; ++turn) {
            ::nfs::CodeAt<TurnFn>(0x0077bba0u)(
                object, kOne, reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector), 0);

            const int row = object->rowIndex;
            unsigned char* const entry =
                static_cast<unsigned char*>(reinterpret_cast<void*>(::nfs::world::PublishedRoadNetwork().segments)) +
                row * 0x16;
            At<unsigned short>(entry, 0x0a) |= 0x8000u;

            unsigned flags = At<unsigned short>(entry, 0x0a);
            if (object->unk_8c == 1) {
                flags |= 0x4u;
            } else {
                flags &= 0xfffbu;
            }
            At<unsigned short>(entry, 0x0a) = static_cast<unsigned short>(flags);
        }
    }
}

void RaceStatus::CollectRouteNodes() {
    unsigned collected = 0;
    void* head = GameplayObjectRegistry::MarkerHead();
    void* node = head;
    if (node != nullptr) {
        // The first step reads the flag as a word against 0x100; every later
        // one reads the same bit as the byte at +0x19 against 1.
        while ((At<unsigned short>(node, 0x18) & 0x100u) == 0) {
            node = At<void*>(node, 0x24);
            if (node == head) {
                node = nullptr;
                break;
            }
        }
    }

    unsigned char* out = pad_4508;
    while (node != nullptr) {
        void* value = ::nfs::attrib::GetValuePtr(static_cast<unsigned char*>(node) + 4,
                                  kNodeFlagKey, 0);
        if (value == nullptr) {
            value = ::nfs::attrib::DefaultValuePtr(1);
        }
        if (*static_cast<unsigned char*>(value) == 0) {
            At<void*>(out, 0) = node;
            ++collected;
            out += 4;
        }

        node = At<void*>(node, 0x24);
        head = GameplayObjectRegistry::MarkerHead();
        if (node == head) {
            break;
        }
        bool flagged = false;
        for (;;) {
            if ((At<unsigned char>(node, 0x19) & 0x01u) != 0) {
                flagged = true;
                break;
            }
            node = At<void*>(node, 0x24);
            if (node == head) {
                break;
            }
        }
        if (!flagged) {
            break;
        }
    }

    field_4504 = collected;
}

void RaceStatus::DetermineRaceLength() {
    ResetRouteLength();
    auto* const description = static_cast<RaceParameters*>(parameters);
    if (description == nullptr) return;
    if (description->Read<unsigned>(0xb0a24adcu) == 0) return;
    Global<unsigned char>(NFS_LOCATION_ADDRESS(kRunning)) = 1;

    RouteLengthScratch route;
    CaptureRouteSamples(*description, route);
    MeasureRouteSegments(*description, route);
    MarkRouteRoads(route);
    CollectRouteNodes();
    ::nfs::sweep13::Destructor_76e220(&route.navigation);
}

}  // namespace nfs::race
