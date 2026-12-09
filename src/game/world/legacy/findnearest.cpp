#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/object_index_storage.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#if defined(__linux__)
#include "core/log.h"
#endif
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/camera/legacy/probe.h"
#include "game/camera/movers/track_camera_mover.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// FindNearest, zCamera.obj.

// zCamera.obj: the nearest qualifying vehicle for a camera.

namespace nfs::world {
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

#if defined(__linux__)
unsigned nearestTraceRecords = 0;

void TraceNearestCandidate475170(unsigned& candidates, void* entry, unsigned entryClass,
                                void* recordMethod, void* record,
                                unsigned recordEnabled, void* part,
                                unsigned fetched, unsigned active,
                                void* activeMethod, const char* gate) {
    if (candidates++ >= 8 || nearestTraceRecords >= 64) return;
    ++nearestTraceRecords;
    ::nfs::LogInfo("Pursuit candidate: entry=%p entryVtable=%p class=%08x recordMethod=%p record=%p record2c=%u part=%p partVtable=%p fetch=%u active=%u activeMethod=%p gate=%s",
        entry, *static_cast<void**>(entry), entryClass, recordMethod, record, recordEnabled, part,
        fetched && part ? *static_cast<void**>(part) : nullptr,
        fetched, active, activeMethod, gate);
}

void TraceNearest475170(void* self, const unsigned* rejected, const float* best,
                       bool empty, bool result) {
    if (nearestTraceRecords >= 64) return;
    ++nearestTraceRecords;
    unsigned bestBits;
    __builtin_memcpy(&bestBits, best, sizeof bestBits);
    void* const owner = At<void*>(self, 0x254);
    ::nfs::LogInfo("Pursuit target: camera=%p owner=%p key=%08x result=%u returnGate=%s bestBits=%08x seen=%u inactiveOrClass=%u interfaceMissing=%u recordMissingOrDisabled=%u ownerMissing=%u ownerMismatch=%u partMissingOrInactive=%u partPositiveOrUnordered=%u blocked=%u selected=%u",
        self, owner, owner ? At<unsigned>(owner, 0x94) : 0u,
        static_cast<unsigned>(result), empty ? "empty-list" : result ? "found" :
            rejected[9] ? "distance-limit" : "no-qualifying-cop", bestBits,
        rejected[0], rejected[1], rejected[2], rejected[3], rejected[4],
        rejected[5], rejected[6], rejected[7], rejected[8], rejected[9]);
}
#define NFS_NEAREST_COUNT(index) (++rejected[index])
#else
#define NFS_NEAREST_COUNT(index) ((void)0)
#endif

}  // namespace

// 0x00475170, 470 bytes. Walks the object list at [0x0092CE9C] (count
// [0x0092CEA4], both reread each step). An entry qualifies when slot 0x88
// says so, its slot 0x44 word equals [0x0092C52C], its interface 0x00403700
// answers (slot 0x64) a record with byte +0x2C set whose +0x1C object's slot
// 0x70 equals the word +0x94 of this's +0x254, 0x0040E100 finds its part,
// the part's slot 0x14 says so and its slot 0x74 is not above zero. Its
// position (slot 0xC) seated as (z, -x, y) must not be blocked from this's
// +0x1C +0x40 (0x00468A90); the nearest such to this's +0x254 +0x20
// (0x0045F340), starting from 300, goes to the stack word. The answer is
// whether that distance ended below [0x00894AE4]. Thiscall, `ret 0x4`.
using Nearest475170TestFn = bool NFS_THISCALL(void* self);
using Nearest475170QueryFn = void* NFS_THISCALL(void* self);
using Nearest475170FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Nearest475170IntFn = int NFS_THISCALL(void* self);
using Nearest475170FetchFn = bool NFS_THISCALL(void* self, void** out);
using Nearest475170WideFn = long double NFS_THISCALL(void* self);
using Nearest475170DistanceFn = long double(const void* a, const float* b);

bool NFS_THISCALL FindNearest_475170(void* self, float* out) {
    auto* const obj = static_cast<::nfs::camera::TrackCameraMover*>(self);
    volatile float best = 300.0f;
#if defined(__linux__)
    unsigned rejected[10]{};
    unsigned tracedCandidates = 0;
#endif
    void** it = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
    if (it == Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)))) {
#if defined(__linux__)
        const float roundedBest = best;
        TraceNearest475170(self, rejected, &roundedBest, true, false);
#endif
        return false;
    }
    do {
        NFS_NEAREST_COUNT(0);
        void* const entry = *it;
        if (entry == nullptr ||
            !Slot<Nearest475170TestFn>(entry, 0x88)(entry)) {
            NFS_NEAREST_COUNT(1);
            continue;
        }
        const unsigned entryClass = *static_cast<unsigned*>(
            Slot<Nearest475170QueryFn>(entry, 0x44)(entry));
        if (entryClass != NFS_OBJ(carVehicleKindHash)) {
            NFS_NEAREST_COUNT(1);
            continue;
        }
        {
            void* const found = ::nfs::Named<Nearest475170FindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(entry, 0x4), CodeAddress(0x00403700u));
            if (found == nullptr) {
                NFS_NEAREST_COUNT(2);
                continue;
            }
            auto* const recordMethod = Slot<Nearest475170QueryFn>(found, 0x64);
            void* const record = recordMethod(found);
            const unsigned recordEnabled = record ? At<unsigned char>(record, 0x2c) : 0u;
            if (record == nullptr || recordEnabled == 0) {
                NFS_NEAREST_COUNT(3);
#if defined(__linux__)
                TraceNearestCandidate475170(tracedCandidates, entry, entryClass,
                    reinterpret_cast<void*>(recordMethod), record, recordEnabled,
                    nullptr, 0u, 0u, nullptr, record ? "record-disabled" : "record-null");
#endif
                continue;
            }
            void* const owner = At<void*>(record, 0x1c);
            if (owner == nullptr) {
                NFS_NEAREST_COUNT(4);
                continue;
            }
            const int wanted = At<int>(obj->target, 0x94);
            if (Slot<Nearest475170IntFn>(owner, 0x70)(owner) != wanted) {
                NFS_NEAREST_COUNT(5);
                continue;
            }
            void* part = nullptr;
            const bool fetched = ::nfs::CodeAt<Nearest475170FetchFn>(0x0040e100u)(entry, &part);
            auto* const activeMethod = fetched && part ? Slot<Nearest475170TestFn>(part, 0x14) : nullptr;
            const bool active = fetched && part ? activeMethod(part) : false;
            if (!fetched || part == nullptr || !active) {
                NFS_NEAREST_COUNT(6);
#if defined(__linux__)
                TraceNearestCandidate475170(tracedCandidates, entry, entryClass,
                    reinterpret_cast<void*>(recordMethod), record, recordEnabled,
                    part, static_cast<unsigned>(fetched), static_cast<unsigned>(active),
                    reinterpret_cast<void*>(activeMethod),
                    !fetched ? "fetch-false" : !part ? "part-null" : "part-inactive");
#endif
                continue;
            }
            if (!(Slot<Nearest475170WideFn>(part, 0x74)(part) <=
                  NFS_OBJ(sharedFloatZero))) {
                NFS_NEAREST_COUNT(7);
                continue;
            }
            const float* const spot = static_cast<const float*>(
                Slot<Nearest475170QueryFn>(entry, 0xc)(entry));
            float seated[3];
            ::nfs::CopyWords(&seated[0], &spot[2], 1);
            seated[1] = -spot[0];
            ::nfs::CopyWords(&seated[2], &spot[1], 1);
            if (::nfs::Named<::nfs::camera::ProbeFlipped_468a90Fn>(&::nfs::camera::ProbeFlipped_468a90)(
                    static_cast<unsigned char*>(obj->renderer) + 0x40,
                    seated)) {
                NFS_NEAREST_COUNT(8);
                continue;
            }
            const long double distance =
                ::nfs::CodeAt<Nearest475170DistanceFn>(0x0045f340u)(
                    static_cast<unsigned char*>(obj->target) +
                        0x20,
                    seated);
            if (distance < best) {
                NFS_NEAREST_COUNT(9);
                best = distance;
                ::nfs::CopyWords(out, seated, 3);
            }
        }
    } while (++it !=
             Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u))));
    const bool result = best < NFS_OBJ(sharedFloat300);
#if defined(__linux__)
    const float roundedBest = best;
    TraceNearest475170(self, rejected, &roundedBest, false, result);
#endif
    return result;
}

#undef NFS_NEAREST_COUNT

}  // namespace nfs::world

NFS_BIND_CODE(0x00475170, nfs::world::FindNearest_475170);
NFS_DIAGNOSTIC_CODE(0x00475170, nfs::world::FindNearest_475170);
