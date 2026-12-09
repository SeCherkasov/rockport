#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/net/legacy/bitstream_units.h"
#include "game/world/original_data/objects.h"
#include "game/sim/bound_interface_registry.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/memory/runtime_memory.h"
#include "game/world/vehicles/car_state_record.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/onlineracer.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/race/racers/racerslot.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL PublishViewState_740c90(void* self, void* holder);
}  // namespace nfs::math
namespace nfs::net {
void NFS_THISCALL StepRecord_75f200(void* self, void* stream, unsigned flags);
}  // namespace nfs::net
namespace nfs::race {
unsigned char NFS_THISCALL Report_734b90(void* self);
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void* NFS_THISCALL Spawn_74d430(void* self, unsigned key);
}  // namespace nfs::world



// Destroy, Import, StepSlot, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Find75e210Fn = void* NFS_THISCALL(void* list, unsigned key);
using Test75e210Fn = bool NFS_THISCALL(void* self);
using Lock75e210Fn = void NFS_THISCALL(void* mutex);
using Mode75e210Fn = int NFS_THISCALL(void* self);
using SetMode75e210Fn = void NFS_THISCALL(void* self, int mode);
using Report75e210Fn = unsigned char NFS_THISCALL(void* state);
using View75e210Fn = void NFS_THISCALL(void* state, void* holder);
using Spawn75e210Fn = void* NFS_THISCALL(void* self, unsigned key);
using Search75e210Fn = void*(void* first, void* last, unsigned key);
using Release75e210Fn = void NFS_THISCALL(void* self);
using Delete75e210Fn = void* (void* block);
using Erase75e210Fn = void* NFS_THISCALL(void* tree, void* result,
                                         void* node);
using Import75e210Fn = void NFS_THISCALL(void* self, void* simable,
                                         float step, float time);

}  // namespace

// 0x0075E210, 1074 bytes. Imports a simable into an extrapolated car and
// into every child of its map. Null does nothing. While +0xF94 is 0.0
// (0x0075E233, mask 0x44 + jp: NaN is "non-zero") and the simable's list
// finds 0x004039C0 whose slot +0x40 says yes, +0xF94 becomes time plus
// 0x00895074. Under the mutex at +0xF90 the current record (+0xF8C, stride
// 0x74) is stamped (0x007407C0) when +0xF9F is clear, +0xF94 is positive
// (0x0075E296, 0x41 + jne) and either bit 2 of +0x73 is clear or its +0x6C
// is not above +0xF94 (0x0075E2AC, 0x41 + jp: NaN goes to the other arm);
// otherwise it is carried to the time (0x00740A30) and +0xF94 cleared. The
// record is copied to +0xEF4, and the ring up to +0xF88 is walked: a record
// not above +0xF94 (0x0075E313, 0x41 + jnp) or one that blends toward the
// copy (0x007349B0) becomes current. The part the list finds for
// 0x004040E0 is then driven through slots +0x38/+0x34/+0xC4/+0x88 (the two
// time tests at 0x0075E389 and 0x0075E3BC are 0x5 + jnp/jp: "less than
// 0x008B2C0C"), and each child of +0xF6C imports the vehicle its key maps
// to in 0x009B08A8 (spawned through 0x0074D430 when missing); a child whose
// +0xEEC is behind ours (0x0075E5DB, 0x41 + jne) is released, destroyed and
// erased. Thiscall, three stack words, `ret 0xc`.
void NFS_THISCALL Import_75e210(void* self, void* simable, float step,
                                float time) {
    if (simable == nullptr) {
        return;
    }
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (At<float>(at, 0xf94) == 0.0f) {
        void* const clock = ::nfs::Named<Find75e210Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(simable, 0x4), CodeAddress(0x004039c0u));
        if (clock != nullptr && Slot<Test75e210Fn>(clock, 0x40)(clock)) {
            At<float>(at, 0xf94) = static_cast<long double>(time) +
                                   NFS_OBJ(sharedFloat0p2);
        }
    }
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f90);
    const int index = At<int>(at, 0xf8c);
    unsigned char* const record = at + index * 0x74;
    bool stamp = false;
    if (At<unsigned char>(at, 0xf9f) == 0u && At<float>(at, 0xf94) > 0.0f) {
        stamp = (At<unsigned char>(record, 0x73) & 4u) == 0u ||
                At<float>(record, 0x6c) <= At<float>(at, 0xf94);
    }
    if (stamp) {
        ::nfs::world::CarStateRecord::CaptureFrom(reinterpret_cast<::nfs::world::CarStateRecord*>(record), simable,
                                                  At<float>(at, 0xf94));
    } else {
        ::nfs::world::CarStateRecord::AdvanceTo(reinterpret_cast<::nfs::world::CarStateRecord*>(record), time);
        At<float>(at, 0xf94) = 0.0f;
    }
    unsigned char* const state = at + 0xef4;
    ::nfs::CopyWords(state, record, 0x1d);
    int next = index + 1 >= 0x20 ? 0 : index + 1;
    while (next != At<int>(at, 0xf88)) {
        unsigned char* const other = at + next * 0x74;
        if (At<float>(other, 0x6c) <= At<float>(at, 0xf94)) {
            At<int>(at, 0xf8c) = next;
        } else {
            ::nfs::world::CarStateRecord::AdvanceTo(reinterpret_cast<::nfs::world::CarStateRecord*>(other), time);
            if (::nfs::world::CarStateRecord::BlendInto(reinterpret_cast<::nfs::world::CarStateRecord*>(other), reinterpret_cast<::nfs::world::CarStateRecord*>(state),
                                                          step)) {
                At<int>(at, 0xf8c) = next;
            }
        }
        next = next + 1 >= 0x20 ? 0 : next + 1;
    }

    void* const part = ::nfs::Named<Find75e210Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x004040e0u));
    if (part != nullptr) {
        // 0x0075E389: 0x5 + jnp, set only when the gap is below the limit.
        const bool recent =
            static_cast<long double>(time) - At<float>(at, 0xf80) <
            NFS_OBJ(sharedFloat1p2);
        long double gap = static_cast<long double>(time) - At<float>(at, 0xeec);
        if (gap < 0.0f) {
            gap = -gap;
        }
        if (gap + gap < NFS_OBJ(sharedFloat1p2)) {
            if (Slot<Mode75e210Fn>(part, 0x38)(part) != 1) {
                reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f9c = 1u;
            } else if (Slot<Test75e210Fn>(part, 0xc4)(part) ||
                       !recent) {
                reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f9c = 0u;
            }
        } else {
            if (Slot<Mode75e210Fn>(part, 0x38)(part) != 0) {
                Slot<SetMode75e210Fn>(part, 0x34)(part, 0);
            }
            reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f9e = 0u;
            reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f9c = 0u;
        }
        bool publish = false;
        if (At<unsigned char>(at, 0xfa0) != 0u) {
            void* const other = ::nfs::Named<Find75e210Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(simable, 0x4), CodeAddress(0x00403770u));
            if (other != nullptr) {
                Slot<SetMode75e210Fn>(other, 0x10)(other, 0);
            }
            At<unsigned char>(at, 0xfa0) = 0u;
            publish = true;
        }
        if (reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f9c != 0u) {
            bool ready;
            if (Slot<Mode75e210Fn>(part, 0x38)(part) == 0) {
                ready = ::nfs::Named<Report75e210Fn>(&::nfs::race::Report_734b90)(state) !=
                        0u;
            } else {
                ready = !Slot<Test75e210Fn>(part, 0xc4)(part);
            }
            if (Slot<Mode75e210Fn>(part, 0x38)(part) != 1 && ready &&
                recent) {
                Slot<SetMode75e210Fn>(part, 0x34)(part, 1);
                publish = true;
            } else if (At<unsigned char>(at, 0xf9f) != 0u) {
                publish = true;
            }
        } else if (Slot<Mode75e210Fn>(part, 0x38)(part) == 1) {
            Slot<SetMode75e210Fn>(part, 0x34)(part, 2);
            publish = false;
        }
        At<int>(at, 0xf84) = Slot<Mode75e210Fn>(part, 0x38)(part);
        if (publish) {
            ::nfs::world::CarStateRecord::ExportAxisZ(reinterpret_cast<::nfs::world::CarStateRecord*>(state), part);
        }
        if (Slot<Test75e210Fn>(part, 0x88)(part) &&
            At<unsigned char>(at, 0xfa0) == 0u) {
            ::nfs::Named<View75e210Fn>(&::nfs::math::PublishViewState_740c90)(state, simable);
        }
    }

    if (reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f6c != nullptr) {
        void* it = *At<void**>(reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f6c, 0x4);
        while (it != At<void*>(reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f6c, 0x4)) {
            void* const node = it;
            reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&it)->Next(
                ::nfs::containers::OrderedTreeNilByte::Byte15);
            const unsigned key = At<unsigned>(node, 0xc);
            unsigned* const vehicles = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009B08A8));
            void* vehicle = nullptr;
            bool spawn = true;
            if (vehicles[key] == 0u) {
                void* const child = At<void*>(node, 0x10);
                vehicle = ::nfs::Named<Spawn75e210Fn>(&::nfs::world::Spawn_74d430)(
                    At<void*>(child, 0xf7c), At<unsigned>(child, 0xf68));
                if (vehicle == nullptr) {
                    continue;
                }
                vehicles[key] = At<unsigned>(vehicle, 0x8);
                spawn = false;
            } else {
                unsigned char* const table =
                    reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
                void* const found = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(table,
                                 table + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8,
                                 vehicles[key]);
                if (found != nullptr) {
                    vehicle = At<void*>(found, 0x4);
                    spawn = vehicle == nullptr;
                }
            }
            if (spawn) {
                void* const child = At<void*>(node, 0x10);
                vehicle = ::nfs::Named<Spawn75e210Fn>(&::nfs::world::Spawn_74d430)(
                    At<void*>(child, 0xf7c), At<unsigned>(child, 0xf68));
                vehicles[key] = At<unsigned>(vehicle, 0x8);
            }
            ::nfs::Named<Import75e210Fn>(&::nfs::world::Import_75e210)(
                At<void*>(node, 0x10), vehicle, step, time);
            if (At<float>(at, 0xeec) >
                At<float>(At<void*>(node, 0x10), 0xeec)) {
                Slot<Release75e210Fn>(vehicle, 0x8)(vehicle);
                vehicles[key] = 0u;
                void* const child = At<void*>(node, 0x10);
                if (child != nullptr) {
                    ::nfs::frontend::OnlineRacer::Destroy(child);
                    ::nfs::memory::runtime::Release(child);
                }
                void* erased;
                ::nfs::CodeAt<Erase75e210Fn>(0x0075dc50u)(
                    reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f6c, &erased, node);
            }
        }
    }
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<::nfs::frontend::OnlineRacer*>(at)->field_f90);
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
inline long double Wide732e00(float value) { return value; }
constexpr auto kOne732e00 = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);   // 1.0f


// A wide quotient truncated, then raised by one when the truncation fell
// below its float rounding. The original keeps the quotient wide for the
// first _ftol and compares against the `fst` slot: `fcom` of the truncated
// integer against the slot, mask 0x5 with `jp` past the `fadd`, so only
// "less" adds one -- equal, greater and unordered keep it.
int CeilOfRatio732e00(long double quotient) {
    volatile float slot = static_cast<float>(quotient);
    const float rounded = slot;
    long double value = ::nfs::math::IntegerConversion::ToInt32(quotient);
    if (value < Wide732e00(rounded)) {
        value += Global<const float>(NFS_LOCATION_ADDRESS(kOne732e00));
    }
    return ::nfs::math::IntegerConversion::ToInt32(value);
}
// 0x0075F200: thiscall, `ret 0x8`.
using StepRecord75f4f0Fn = void NFS_THISCALL(void* self, void* stream,
                                             unsigned flags);

}  // namespace

// 0x0075F4F0, 108 bytes. Steps the record in slot `index` (+0x08 table)
// when the stream's span, +0x400 minus +0x404 over the int at 0x008B5E88
// and rounded up, is above one. An empty slot does nothing. thiscall,
// `ret 0xc`.
void NFS_THISCALL StepSlot_75f4f0(void* self, unsigned index, void* stream,
                                  unsigned flags) {
    void* const record = ::nfs::race::RacerSlotAtIndex(self, index);
    if (record == nullptr) {
        return;
    }
    auto* const source = static_cast<::nfs::net::BitStreamRecord*>(stream);
    const unsigned end = static_cast<unsigned>(source->field_404);
    __asm__ volatile("" ::: "memory");
    // Original 0x0075F50E subtracts DWORDs before the signed x87 load.
    const unsigned bits = static_cast<unsigned>(source->field_400) - end;
    int span;
    __builtin_memcpy(&span, &bits, 4);
    const long double quotient =
        static_cast<long double>(span) /
        static_cast<long double>(Global<const int>(NFS_AT(bitsPerStreamByte)));
    if (CeilOfRatio732e00(quotient) > 1) {
        ::nfs::Named<StepRecord75f4f0Fn>(&::nfs::net::StepRecord_75f200)(record, stream, flags);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075e210, nfs::world::Import_75e210);
NFS_DIAGNOSTIC_CODE(0x0075e210, nfs::world::Import_75e210);
NFS_BIND_CODE(0x0075f4f0, nfs::world::StepSlot_75f4f0);
NFS_DIAGNOSTIC_CODE(0x0075f4f0, nfs::world::StepSlot_75f4f0);
