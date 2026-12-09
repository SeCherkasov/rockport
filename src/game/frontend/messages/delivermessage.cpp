#include "game/race/status/race_publication.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/trackstreamer.h"
#include "game/stl/algorithms/byte_record_sort.h"
#include "game/sim/world.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/loading/events.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/race/legacy/gmanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL Classify_56d750(const void* self);
unsigned short NFS_THISCALL Bump_56d740(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::stl {
void NFS_THISCALL ListClear_5e5c10(void* self);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

// 0x005DDD20, 141 bytes. Delivers an SMS: the career settings (+0xA8 of the
// object at +0x10 of 0x0091CF90) hand out message `id` (0x56D720); a
// message not yet seen (+0x1 zero) is marked 2, stamped with the next
// sequence number (0x56D740) at +0x2, and a 12-byte event (0x627400) built
// for it (0x620F80). The EH frame only guards the event. ecx unused;
// stdcall, one stack word, `ret 0x4`.


// 0x005E4940, 250 bytes. GManager::GatherVisibleIcons: every icon of the
// list (+0x2C0 count, +0x2C4 array) with bits 0 and 1 of its byte +0x2 set
// is gathered with a distance key. The reference point starts as the
// three words at 0x008A2FB4; with a viewer, its target (slot +0x4) gives
// a position (slot +0x60) whose +0x8 and +0x4 replace the first and third.
// The key is _ftol (0x7C4B80) of the wide sum dx*dx + dz*dz, dx from +0x10
// and dz from +0x18 of the icon -- or 0 without a target -- and with a
// target the pairs are sorted by 0x5DDB20 (qsort 0x7C5250). The icons go
// out in that order; answers their count. Thiscall, two stack words,
// `ret 0x8`.
int NFS_THISCALL GatherVisibleIcons_5e4940(void* self, void** out,
                                           void* viewer) {
    auto* const manager = static_cast<::nfs::race::GManager*>(self);
    using TargetFn = void* NFS_THISCALL(void* viewer);
    using PositionFn = const unsigned char* NFS_THISCALL(void* target);
    struct Pair {
        unsigned char* icon;
        int key;
    };
    float point[3];
    ::nfs::StoreWord<unsigned>(point, 0x0, ::nfs::math::vectorConstants.ZeroVectorBits(0));
    At<unsigned>(point, 0x4) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    ::nfs::StoreWord<unsigned>(point, 0x8, ::nfs::math::vectorConstants.ZeroVectorBits(2));
    Pair pairs[200];
    void* target = nullptr;
    if (viewer != nullptr) {
        target = Slot<TargetFn>(viewer, 0x4)(viewer);
        if (target != nullptr) {
            const unsigned char* const position =
                Slot<PositionFn>(target, 0x60)(target);
            ::nfs::StoreWord<unsigned>(point, 0x0,
                At<unsigned>(const_cast<unsigned char*>(position), 0x8));
            ::nfs::StoreWord<unsigned>(point, 0x8,
                At<unsigned>(const_cast<unsigned char*>(position), 0x4));
        }
    }
    int count = 0;
    const unsigned total = manager->field_2c0;
    unsigned char** const icons = At<unsigned char**>(self, 0x2c4);
    for (unsigned i = 0; i < total; ++i) {
        unsigned char* const icon = icons[i];
        const unsigned char bits = At<unsigned char>(icon, 0x2);
        if ((bits & 1) == 0 || ((bits >> 1) & 1) == 0) {
            continue;
        }
        pairs[count].icon = icon;
        int key = 0;
        if (target != nullptr) {
            const long double dz =
                static_cast<long double>(At<float>(icon, 0x18)) -
                At<float>(point, 0x8);
            const long double dx =
                static_cast<long double>(At<float>(icon, 0x10)) -
                At<float>(point, 0x0);
            key = ::nfs::math::IntegerConversion::ToInt32(dx * dx + dz * dz);
        }
        pairs[count].key = key;
        ++count;
    }
    if (target != nullptr) {
        ::nfs::stl::ByteRecordSort::Sort(pairs, count, 8u, CodeAddress<::nfs::stl::RecordComparison*>(0x005ddb20u));
    }
    for (int i = 0; i < count; ++i) {
        out[i] = pairs[i].icon;
    }
    return count;
}

// 0x005EC160, 168 bytes. Walks the message list at +0x2A8: each entry's
// id (+0x8) names a career SMS (0x56D720 on the profile at
// [0x91CF90]+0x10, +0xA8) that is marked delivered (+0x1 = 2) and stamped
// with the next serial (0x56D740) at +0x2; the first id whose message
// qualifies (0x56D750) is the answer, else the first entry's id when the
// list (size +0x2AC) is not empty, else -1. The list is then cleared
// (0x5E5C10 on +0x2A4). Thiscall, bare `ret`.


// 0x005EBC80, 270 bytes. Starts a world-service jump to the marker of
// `key` (0x5DD930) when a world exists ([0x91E000]) with no race running
// (+0x1960) and no jump pending (+0x2B4): pushes a fade-on event
// (0x627400, 0xC bytes, 0x62C9A0 with 0), clears 0x9AAC81, streams around
// the marker's position (0x6F1170), puts player 1's vehicle (0x425200,
// interface 0x4040E0) there by slots +0x68 and +0x84, and records the
// garage flag at +0x2B5, the key at +0x2B8 and the pending flag. The EH
// frame only guards the event. Thiscall, two stack words, `ret 0x8`.
bool NFS_THISCALL StartWorldService_5ebc80(void* self, unsigned key,
                                           bool garage) {
    using MarkerFn = void* NFS_THISCALL(void* self, unsigned key);
    using AllocateFn = void*(unsigned bytes);
    using FadeOnFn = void NFS_THISCALL(void* event, int kind);
    using PlayerFn = void*(unsigned index);
    using ObjectFn = void* NFS_THISCALL(void* player);
    using FindFn = void* NFS_THISCALL(void* list, unsigned iid);
    using PlaceFn = void NFS_THISCALL(void* iface, const void* position,
                                      const void* heading);
    using PlainSlotFn = void NFS_THISCALL(void* object);
    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (world == nullptr || At<unsigned>(world, 0x1960) != 0 ||
        At<unsigned char>(self, 0x2b4) != 0) {
        return false;
    }
    unsigned char* const marker = static_cast<unsigned char*>(
        ::nfs::CodeAt<MarkerFn>(0x005dd930u)(self, key));
    if (marker == nullptr) {
        return false;
    }
    void* const event = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0xc);
    if (event != nullptr) {
        ::nfs::frontend::FadeScreenEvent::Construct(event, 0);
    }
    Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 0;
    sim::SimulationWorld::SetStreamingPosition(
        reinterpret_cast<const float*>(marker + 0x28), false);
    void* const player = ::nfs::CodeAt<PlayerFn>(0x00425200u)(1);
    void* const object = Slot<ObjectFn>(player, 0x4)(player);
    void* const iface = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                                    CodeAddress(0x004040e0u));
    if (iface != nullptr) {
        Slot<PlaceFn>(iface, 0x68)(iface, marker + 0x28, marker + 0x34);
        Slot<PlainSlotFn>(iface, 0x84)(iface);
    }
    At<unsigned char>(self, 0x2b5) = garage;
    At<unsigned>(self, 0x2b8) = key;
    At<unsigned char>(self, 0x2b4) = 1;
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005e4940, nfs::frontend::GatherVisibleIcons_5e4940);
NFS_DIAGNOSTIC_CODE(0x005e4940, nfs::frontend::GatherVisibleIcons_5e4940);
NFS_BIND_CODE(0x005ebc80, nfs::frontend::StartWorldService_5ebc80);
NFS_DIAGNOSTIC_CODE(0x005ebc80, nfs::frontend::StartWorldService_5ebc80);
