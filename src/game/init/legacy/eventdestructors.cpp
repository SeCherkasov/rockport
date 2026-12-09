#include "game/init/events/event_timing.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/attrib/instances/default_value.h"
#include "game/sim/interface_list_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/message/events/arena_storage.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/frontend/language/language_services.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/world.h"
#include "game/race/status/race_status.h"
#include "game/car/physics/articulation_binding.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "game/camera/controllers/camera_track_car_moment.h"
#include "game/sim/clock.h"
#include "game/sim/effect.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a69a4.h"
#include "game/init/legacy/class_008a75a8.h"
#include "game/init/legacy/class_008a76d0.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

namespace nfs::sweep12 {
}  // namespace nfs::sweep12

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformPoint(const float* point, const void* matrix, float* result);;
using TransformPointFn = void(const float* point, const void* matrix, float* result);;
}  // namespace nfs::math

namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
using Hermes_Message_DeliverFn = void NFS_THISCALL (void* self);
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::message {
unsigned* MNotifyVehicleDestroyed__GetKind(unsigned* out);
unsigned* MSetTrafficSpeed__GetKind(unsigned* out);
void* NFS_THISCALL FindEntry_620c60(void* self, unsigned key);
}  // namespace nfs::message
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void* self, const char* text);
}  // namespace nfs::sweep06
namespace nfs::sweep19 {
void NFS_THISCALL BeginStep_75c760(void* self, void* first, void* second);
}  // namespace nfs::sweep19
namespace nfs::world {
}  // namespace nfs::world



// Destroy, Destruct, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00620290, 84 bytes. Destructor body: vtable 0x008A6728; when the game
// manager at 0x0091E00C exists, the word +0x8 is queued on it as a message
// (0x005F5120, thiscall, `ret 0x4`); the base vtable 0x008A66F8 goes back.
// Thiscall, no stack words, bare `ret`. The EH frame only unwinds.
void NFS_THISCALL Destroy_620290(void* self) {
    using QueueFn = void NFS_THISCALL(void* manager, unsigned message);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A671C, __builtin_offsetof(::nfs::copy::Rdata_008A671C, field_0C));
    void* const manager = ::nfs::attrib::GameplayManager::Current();
    if (manager != nullptr) {
        ::nfs::CodeAt<QueueFn>(0x005f5120u)(manager,
                                            At<unsigned>(self, 0x8));
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00620930, 91 bytes. Destructor body: vtable 0x008A6820; when the
// memory card at 0x0091CB20 allows an autosave (0x005184D0, thiscall,
// `ret 0x4`, with 0; answer in al) its byte +0x1F is set; the base vtable
// 0x008A66F8 goes back. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_620930(void* self) {
    using AllowFn = bool NFS_THISCALL(void* card, unsigned forced);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6810, __builtin_offsetof(::nfs::copy::Rdata_008A6810, field_10));
    if (::nfs::CodeAt<AllowFn>(0x005184d0u)(NFS_OBJ(bss_0091CB20, .field_00),
                                            0u)) {
        At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x1f) = 1u;
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// 0x004B9030, bare `ret`; the original loads ecx before the call.
using Mark62cb00Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00621220, 80 bytes. Event destructor: own vtable 0x008A6988, then,
// when the object at 0x00911FA8 exists, 0x004B9030 on it; the base vtable
// 0x008A66F8 goes back. Thiscall, bare `ret`. The EH frame only unwinds.
void NFS_THISCALL Destroy_621220(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A697C, __builtin_offsetof(::nfs::copy::Rdata_008A697C, field_0C));
    void* const owner = NFS_OBJ(bss_00911FA8, .field_00);
    if (owner != nullptr) {
        ::nfs::CodeAt<Mark62cb00Fn>(0x004b9030u)(owner);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x0075C760, thiscall, two stack words, `ret 0x8`.
using Step62cb00Fn = void NFS_THISCALL(void* self, void* first,
                                       void* second);

}  // namespace

// 0x00621290, 79 bytes. Event destructor: own vtable 0x008A69A4, then
// 0x0075C760 on the object at 0x009B2C00 with two nulls; the base vtable
// 0x008A66F8 goes back. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_621290(void* self) {
    auto* const obj = static_cast<::nfs::init::Class_008A69A4*>(self);
    obj->field_0 = NFS_AT(rdata_008A6990, __builtin_offsetof(::nfs::copy::Rdata_008A6990, field_14));
    ::nfs::Named<Step62cb00Fn>(&::nfs::sweep19::BeginStep_75c760)(
        reinterpret_cast<void*>(NFS_AT(carLoaderStorage)), nullptr, nullptr);
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x0065FAF0, Hermes::Message::Deliver, thiscall, bare `ret`.
using Deliver62cb00Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00621490, 79 bytes. Event destructor: own vtable 0x008A6A0C, the word
// at +0xC stored into +0x4 of the message at +0x8, which is then delivered
// (0x0065FAF0); the base vtable 0x008A66F8 goes back. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_621490(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A69F8, __builtin_offsetof(::nfs::copy::Rdata_008A69F8, field_14));
    void* const message = At<void*>(self, 0x8);
    At<unsigned>(message, 0x4) = At<unsigned>(self, 0xc);
    ::nfs::Named<::nfs::frontend::Hermes_Message_DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search638c90Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find638c90Fn = void* NFS_THISCALL(void* list, unsigned id);
// 0x0048CD20, cdecl, one stack word: Dynamics::Articulation::Release.

}  // namespace

// 0x00638C90, 137 bytes. Destructor: the vtable 0x008A6DA4 goes in first, and
// with a handle at +0x8 its simulable (pairs 0x0092FEB4, count 0x0092FEBC)
// finds interface 0x00622540; when found, the articulation at +0x8 of it goes
// to 0x0048CD20 (Dynamics::Articulation::Release). The base vtable 0x008A66F8
// goes in last. Thiscall, no stack words, bare `ret`; the EH frame only
// unwinds.
void NFS_THISCALL Destruct_638c90(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6D90, __builtin_offsetof(::nfs::copy::Rdata_008A6D90, field_14));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find638c90Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00622540u));
                if (face != nullptr) {
                    ::nfs::car::ArticulationRegistry::Release(
                        static_cast<unsigned char*>(face) + 8);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A6E14) whose work is
// done while it is torn down: the traffic of a group is told its speed.

namespace nfs::init {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Search638da0Fn = void*(void* first, void* last, unsigned key);
using Get638da0Fn = void* NFS_THISCALL(void* self);
using Find638da0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Kind638da0Fn = unsigned*(unsigned* out);
using Word638da0Fn = unsigned NFS_THISCALL(void* self);
using Hash638da0Fn = unsigned(const char* text);
using Send638da0Fn = void NFS_THISCALL(void* message, unsigned target);

}  // namespace

// 0x00638DA0, 348 bytes. The simulable of the handle at +0x8 (0x0092FEB4,
// 0x0092FEBC pairs) gives its group through slot 0x14; each member of the
// group's ring (+0x4, the end reread every step) whose vehicle interface
// (0x004040E0 of the member's +0x8) is of the class 0x0092C4F0 (first word
// of its slot 0x44) is sent an MSetTrafficSpeed of 0x1C bytes (kind, 0,
// 0x1C, the answer of slot 0x70 of the vehicle's slot 0x4, 0, 0, 1) to
// the hash of "AIAction". The base vtable 0x008A66F8 goes in on every
// path. Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_638da0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6E00, __builtin_offsetof(::nfs::copy::Rdata_008A6E00, field_14));
    const unsigned handle = At<unsigned>(self, 0x8);
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    void* const group =
        simulable != nullptr ? Slot<Get638da0Fn>(simulable, 0x14)(simulable)
                             : nullptr;
    if (group != nullptr) {
        void* node = At<void*>(At<void*>(group, 0x4), 0x0);
        while (node != At<void*>(group, 0x4)) {
            void* const vehicle = ::nfs::Named<Find638da0Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(At<void*>(node, 0x8), 0x4), CodeAddress(0x004040e0u));
            if (vehicle != nullptr &&
                At<unsigned>(Slot<Get638da0Fn>(vehicle, 0x44)(vehicle), 0x0) ==
                    NFS_OBJ(tractorVehicleKindHash)) {
                unsigned kind = 0u;
                ::nfs::Named<Kind638da0Fn>(&::nfs::message::MSetTrafficSpeed__GetKind)(&kind);
                unsigned message[7];
                message[0] = kind;
                message[1] = 0u;
                message[2] = 0x1cu;
                message[4] = 0u;
                message[5] = 0u;
                message[6] = 1u;
                void* const owner = Slot<Get638da0Fn>(vehicle, 0x4)(vehicle);
                message[3] = Slot<Word638da0Fn>(owner, 0x70)(owner);
                const unsigned target =
                    ::nfs::Named<Hash638da0Fn>(&::nfs::HashString)(
                        reinterpret_cast<const char*>(NFS_AT(aiActionName)));
                ::nfs::CodeAt<Send638da0Fn>(0x00654af0u)(message, target);
            }
            node = At<void*>(node, 0x0);
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search638f00Fn = void*(void* first, void* last, unsigned key);
using Ask638f00Fn = bool NFS_THISCALL(void* self);
using Get638f00Fn = void* NFS_THISCALL(void* self);
// 0x00744D40, cdecl, one stack word: VehicleRenderConn::Find.
using FindConn638f00Fn = void*(void* key);
// 0x00744D70, thiscall, `ret 0x4`.
using Set638f00Fn = void NFS_THISCALL(void* self, int value);

}  // namespace

// 0x00638F00, 172 bytes. Destructor: the vtable 0x008A6E28 goes in first,
// and with a handle at +0x8 its simulable (pairs 0x0092FEB4, count
// 0x0092FEBC) is asked through slot 0x24 (`test al,al`); when it answers,
// the render connection of what slot 0x70 gives (0x00744D40) is told zero
// through 0x00744D70. The base vtable 0x008A66F8 goes in last. Thiscall,
// no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_638f00(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6E1C, __builtin_offsetof(::nfs::copy::Rdata_008A6E1C, field_0C));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr && Slot<Ask638f00Fn>(sim, 0x24)(sim)) {
                void* const key = Slot<Get638f00Fn>(sim, 0x70)(sim);
                void* const conn =
                    ::nfs::CodeAt<FindConn638f00Fn>(0x00744d40u)(key);
                if (conn != nullptr) {
                    ::nfs::CodeAt<Set638f00Fn>(0x00744d70u)(conn, 0);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search639c70Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find639c70Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire639c70Fn = void NFS_THISCALL(void* self, int value);

}  // namespace

// 0x00639C70, 137 bytes. Destructor: the vtable 0x008A6F28 goes in first, and
// with a handle at +0xC its simulable (pairs 0x0092FEB4, count 0x0092FEBC)
// finds interface 0x004040E0; when found, its slot 0xC0 takes zero. The base
// vtable 0x008A66F8 goes in last. Thiscall, no stack words, bare `ret`; the EH
// frame only unwinds.
void NFS_THISCALL Destruct_639c70(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6F18, __builtin_offsetof(::nfs::copy::Rdata_008A6F18, field_10));
    const unsigned handle = At<unsigned>(self, 0xc);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find639c70Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x004040e0u));
                if (face != nullptr) {
                    Slot<Fire639c70Fn>(face, 0xc0)(face, 0);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A703C) whose work is
// done while it is torn down: a vehicle is switched on and, if asked, its
// interface 0x00405000 runs slot 0x10.

namespace nfs::init {
namespace {
using Search63a320Fn = void*(void* first, void* last, unsigned key);
using Find63a320Fn = void* NFS_THISCALL(void* list, unsigned id);
using One63a320Fn = void NFS_THISCALL(void* self, unsigned value);
using Vehicle63a320Fn = void(void* vehicle);
using This63a320Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0063A320, 207 bytes. The vehicle interface (0x004040E0) of the
// simulable of the handle at +0xC (0x0092FEB4, 0x0092FEBC pairs) takes 1
// through slot 0xC0 and is handed to 0x00447770; when +0x8 is not zero, its
// interface 0x00405000, if there is one, runs slot 0x10. The base vtable
// 0x008A66F8 goes in on every path. Thiscall, no stack words, bare `ret`;
// the EH frame only unwinds.
void NFS_THISCALL Destruct_63a320(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7030, __builtin_offsetof(::nfs::copy::Rdata_008A7030, field_0C));
    const unsigned handle = At<unsigned>(self, 0xc);
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    if (simulable != nullptr) {
        void* const vehicle = ::nfs::Named<Find63a320Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(simulable, 0x4), CodeAddress(0x004040e0u));
        if (vehicle != nullptr) {
            Slot<One63a320Fn>(vehicle, 0xc0)(vehicle, 1u);
            ::nfs::CodeAt<Vehicle63a320Fn>(0x00447770u)(vehicle);
            if (At<unsigned>(self, 0x8) != 0u) {
                void* const face = ::nfs::Named<Find63a320Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(vehicle, 0x4), CodeAddress(0x00405000u));
                if (face != nullptr) {
                    Slot<This63a320Fn>(face, 0x10)(face);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A7120) whose work is
// done while it is torn down: a vehicle's render connection is set to 2 and
// its generic message handle shows a translated string.

namespace nfs::init {
namespace {
using Search63a600Fn = void*(void* first, void* last, unsigned key);
using Flag63a600Fn = unsigned char NFS_THISCALL(void* self);
using Word63a600Fn = unsigned NFS_THISCALL(void* self);
using Get63a600Fn = void* NFS_THISCALL(void* self);
using Conn63a600Fn = void*(unsigned id);
using State63a600Fn = void NFS_THISCALL(void* self, unsigned state);
using Find63a600Fn = void* NFS_THISCALL(void* list, unsigned id);
using Text63a600Fn = const char*(unsigned hash);
using Show63a600Fn = void NFS_THISCALL(void* self, const char* text,
                                       unsigned second, unsigned third,
                                       unsigned fourth, unsigned fifth,
                                       unsigned sixth);

}  // namespace

// 0x0063A600, 280 bytes. The simulable of the handle at +0x8 (0x0092FEB4,
// 0x0092FEBC pairs) must answer its slot 0x24. The render connection of its
// slot 0x70 (VehicleRenderConn::Find), when there is one, takes 2 through
// 0x00744D70. Slot 0x20 of the owner from slot 0x20 gives an object whose
// IGenericMessage handle (0x005650B0) shows through slot 0x4 the translated
// 0xB1E2E5C2 with 0, 0xA19BB14C, 0, 0 and 3. The base vtable 0x008A66F8
// goes in on every path. Thiscall, no stack words, bare `ret`; the EH frame
// only unwinds.
void NFS_THISCALL Destruct_63a600(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7118, __builtin_offsetof(::nfs::copy::Rdata_008A7118, field_08));
    const unsigned handle = At<unsigned>(self, 0x8);
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    if (simulable != nullptr &&
        Slot<Flag63a600Fn>(simulable, 0x24)(simulable) != 0) {
        const unsigned id = Slot<Word63a600Fn>(simulable, 0x70)(simulable);
        void* const conn = ::nfs::CodeAt<Conn63a600Fn>(0x00744d40u)(id);
        if (conn != nullptr) {
            ::nfs::CodeAt<State63a600Fn>(0x00744d70u)(conn, 2u);
        }
        void* const owner = Slot<Get63a600Fn>(simulable, 0x20)(simulable);
        void* const object = Slot<Get63a600Fn>(owner, 0x20)(owner);
        if (object != nullptr) {
            void* const message = ::nfs::Named<Find63a600Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(object, 0x4), CodeAddress(0x005650b0u));
            if (message != nullptr) {
                const char* const text =
                    ::nfs::CodeAt<Text63a600Fn>(0x0056bc60u)(0xb1e2e5c2u);
                Slot<Show63a600Fn>(message, 0x4)(message, text, 0u,
                                                  0xa19bb14cu, 0u, 0u, 3u);
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A7138) whose work is
// done while it is torn down: a vehicle's render connection is set to 1 and
// its racer's counter at +0x114 goes up.

namespace nfs::init {
namespace {
using Search63a720Fn = void*(void* first, void* last, unsigned key);
using Flag63a720Fn = unsigned char NFS_THISCALL(void* self);
using Word63a720Fn = unsigned NFS_THISCALL(void* self);
using Conn63a720Fn = void*(unsigned id);
using State63a720Fn = void NFS_THISCALL(void* self, unsigned state);
using Info63a720Fn = void* NFS_THISCALL(void* self, void* simulable);

}  // namespace

// 0x0063A720, 194 bytes. The simulable of the handle at +0x8 (0x0092FEB4,
// 0x0092FEBC pairs) must answer its slot 0x24. The render connection of its
// slot 0x70 (VehicleRenderConn::Find), when there is one, takes 1 through
// 0x00744D70; the racer's info (GRaceStatus::GetRacerInfo on 0x0091E000),
// when there is one, counts one more at +0x114. The base vtable 0x008A66F8
// goes in on every path. Thiscall, no stack words, bare `ret`; the EH frame
// only unwinds.
void NFS_THISCALL Destruct_63a720(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7128, __builtin_offsetof(::nfs::copy::Rdata_008A7128, field_10));
    const unsigned handle = At<unsigned>(self, 0x8);
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    if (simulable != nullptr &&
        Slot<Flag63a720Fn>(simulable, 0x24)(simulable) != 0) {
        const unsigned id = Slot<Word63a720Fn>(simulable, 0x70)(simulable);
        void* const conn = ::nfs::CodeAt<Conn63a720Fn>(0x00744d40u)(id);
        if (conn != nullptr) {
            ::nfs::CodeAt<State63a720Fn>(0x00744d70u)(conn, 1u);
        }
        void* const info = ::nfs::CodeAt<Info63a720Fn>(0x005e8b20u)(
            Global<void*>(::nfs::race::PublishedRaceStatus::Address()), simulable);
        if (info != nullptr) {
            At<unsigned>(info, 0x114) += 1u;
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63a7f0Fn = void*(void* first, void* last, unsigned key);
using Ask63a7f0Fn = bool NFS_THISCALL(void* self);

}  // namespace

// 0x0063A7F0, 152 bytes. Destructor: the vtable 0x008A715C goes in first,
// and with a handle at +0x8 its simulable (pairs 0x0092FEB4, count
// 0x0092FEBC) is asked through slot 0x24 (`test al,al`); when it answers,
// the simulable goes to 0x00479F80. The base vtable 0x008A66F8 goes in
// last. Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63a7f0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7150, __builtin_offsetof(::nfs::copy::Rdata_008A7150, field_0C));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr && Slot<Ask63a7f0Fn>(sim, 0x24)(sim)) {
                camera::TrackCarMoment(static_cast<camera::TrackMomentCar*>(sim));
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63a890Fn = void*(void* first, void* last, unsigned key);
using Ask63a890Fn = bool NFS_THISCALL(void* self);
using Get63a890Fn = void* NFS_THISCALL(void* self);
// 0x00744D40, cdecl, one stack word: VehicleRenderConn::Find.
using FindConn63a890Fn = void*(void* key);
// 0x00744D70, thiscall, `ret 0x4`.
using Set63a890Fn = void NFS_THISCALL(void* self, int value);

}  // namespace

// 0x0063A890, 167 bytes. Destructor: the vtable 0x008A7174 goes in first,
// and with a handle at +0x8 its simulable (pairs 0x0092FEB4, count
// 0x0092FEBC) is asked through slot 0x24 (`test al,al`); when it answers,
// the render connection of what slot 0x70 gives (0x00744D40) is told,
// through 0x00744D70, three when +0x18 is above +0x14 (signed, `jle`) and
// four otherwise, unless +0x18 is one. The base vtable 0x008A66F8 goes in
// last. Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63a890(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7164, __builtin_offsetof(::nfs::copy::Rdata_008A7164, field_10));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr && Slot<Ask63a890Fn>(sim, 0x24)(sim)) {
                void* const key = Slot<Get63a890Fn>(sim, 0x70)(sim);
                void* const conn =
                    ::nfs::CodeAt<FindConn63a890Fn>(0x00744d40u)(key);
                if (conn != nullptr) {
                    const int count = At<int>(self, 0x18);
                    if (count != 1) {
                        ::nfs::CodeAt<Set63a890Fn>(0x00744d70u)(
                            conn, count > At<int>(self, 0x14) ? 3 : 4);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63a940Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63a940Fn = void* NFS_THISCALL(void* list, unsigned id);
using Ask63a940Fn = int NFS_THISCALL(void* self);
using Flag63a940Fn = bool NFS_THISCALL(void* self);
// Slot 0x1C answers in st(0) and goes straight into `fcomp`, so it is
// taken at full width.
using Value63a940Fn = long double NFS_THISCALL(void* self);
using Id63a940Fn = unsigned NFS_THISCALL(void* self);

}  // namespace

// 0x0063A940, 204 bytes. Destructor of an event (vtable 0x008A718C) whose
// work is done while it is torn down: the simulable of the handle at +0x8
// (pairs 0x0092FEB4, count 0x0092FEBC), when its slot 0x20 answers
// non-zero, finds interface 0x00404020; when that one's slot 0x2C answers
// true and its slot 0x1C is not above 0.0f (0x00890968; `test ah,0x41; jp`
// at 0x0063A9D7 sends "greater" and "unordered" past), the car sound state
// of the simulable's slot 0x70 id gets +0xB0 set to 1. The base vtable
// 0x008A66F8 goes in on every path. Thiscall, no stack words, bare `ret`;
// the EH frame only unwinds.
void NFS_THISCALL Destruct_63a940(void* self) {
    RunTimingEventLegacy(self, TimingEventKind::EngineSound);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63af20Fn = void*(void* first, void* last, unsigned key);
// 0x006E8DE0, cdecl, no stack words: Sim::GetTime, in st(0).
using Time63af20Fn = float();
using Stop63af20Fn = void NFS_THISCALL(void* self, float time);

}  // namespace

// 0x0063AF20, 173 bytes. Destructor: the vtable 0x008A7378 goes in first,
// and with a handle at +0x8 its object (pairs 0x00920EAC, count
// 0x00920EB4) has slot 0x58 called with the simulation time (0x006E8DE0,
// narrowed by `fstp DWORD`). The base vtable 0x008A66F8 goes in last.
// Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63af20(void* self) {
    RunTimingEventLegacy(self, TimingEventKind::TimedStop);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63b000Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63b000Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire63b000Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x0063B000, 136 bytes. Destructor: the vtable 0x008A7484 goes in first, and
// with a handle at +0xC its simulable (pairs 0x0092FEB4, count 0x0092FEBC)
// finds interface 0x00405000; when found, its slot 0x4 takes the word at +0x8.
// The base vtable 0x008A66F8 goes in last. Thiscall, no stack words, bare
// `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63b000(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7478, __builtin_offsetof(::nfs::copy::Rdata_008A7478, field_0C));
    const unsigned handle = At<unsigned>(self, 0xc);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find63b000Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00405000u));
                if (face != nullptr) {
                    Slot<Fire63b000Fn>(face, 0x4)(face,
                                                  At<unsigned>(self, 0x8));
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63b120Fn = void*(void* first, void* last, unsigned key);
// 0x006E8DA0, cdecl, no stack words: Sim::GetTimeStep, in st(0).
using Step63b120Fn = float();
using Matrix63b120Fn = void NFS_THISCALL(void* self, float* matrix);
using Owner63b120Fn = void* NFS_THISCALL(void* self);
// 0x00620C60, thiscall, `ret 0x4`: takes a one-word object by value.
using Part63b120Fn = void* NFS_THISCALL(void* self, unsigned word);
// 0x00620B40, thiscall, `ret 0x4`: writes three floats.
using Offset63b120Fn = void NFS_THISCALL(void* self, float* out);
// 0x00486610, cdecl, three stack words: UMath::RotateTranslate.
using Rotate63b120Fn = void(const float* v, const float* matrix,
                            float* out);
// 0x006300B0, thiscall, eight stack words, `ret 0x20`: fills the
// ExplosionParams at `self` and answers it.
using Params63b120Fn = unsigned* NFS_THISCALL(
    void* self, unsigned a, unsigned b, unsigned c, const float* position,
    unsigned handle, bool first, bool second, unsigned flags);
// 0x004023C0, thiscall, `ret 0x4`: UCrc32::UCrc32 from a string.
using Crc63b120Fn = void* NFS_THISCALL(void* self, const char* text);

// The sixteen bytes 0x0041CB10 takes by value: the first three words of the
// ExplosionParams; the fourth is never written by the original either.
struct Header63b120 {
    unsigned words[4];
};
// 0x0041CB10, cdecl, five stack words (the crc and the header).
using Send63b120Fn = void(unsigned crc, Header63b120 header);

}  // namespace

// 0x0063B120, 505 bytes. Destructor: the vtable 0x008A75A8 goes in first.
// With a handle at +0x2C naming an object (pairs 0x00930514, count
// 0x0093051C), and +0x10 and +0xC both not at or below zero
// (0x00890968; `test ah,0x41; jnp`), the ratio +0x10 / +0xC (kept wide
// for the compare, rounded by `fst` for the next one) not above 30
// (0x00894D58), twice the time step (0x006E8DA0) not above the rounded
// ratio, and +0x14 not at or above +0x10 (`test ah,0x1; je`): the object's
// matrix (slot 0x3C) gives the position. When the word at +0x8 differs
// from the one at 0x0091DDBC, slot 0x40 of the object, 0x00620C60 on it
// with that word and 0x00620B40 give an offset, which 0x00486610 carries
// through the matrix into the position; a null answer on the way ends it
// all. The flags are 3, or 7 with +0x20, less 2 with +0x24 and less 1 with
// +0x28; 0x006300B0 fills a local ExplosionParams from +0xC, +0x14, +0x10,
// the position, +0x2C, +0x18 and +0x1C as bools and the flags, and its
// first three words go to 0x0041CB10 with the crc of "Explosion"
// (0x008A7C90). The base vtable 0x008A66F8 goes in last. Thiscall, no
// stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63b120(void* self) {
    RunTimingEventLegacy(self, TimingEventKind::Explosion);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63b9e0Fn = void*(void* first, void* last, unsigned key);
// Slot 0x78 takes a one-word object by value (copied on the stack with
// `push ecx; mov ecx,esp`), thiscall, one stack word.
using Take63b9e0Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x0063B9E0, 140 bytes. Destructor: the vtable 0x008A75E8 goes in first.
// When the word at +0x8 differs from the one at 0x0091DDBC and the handle
// at +0xC names an object (pairs 0x00930514, count 0x0093051C), that
// object's slot 0x78 takes the word at +0x8. The base vtable 0x008A66F8
// goes in last. Thiscall, no stack words, bare `ret`; the EH frame only
// unwinds.
void NFS_THISCALL Destruct_63b9e0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A75D8, __builtin_offsetof(::nfs::copy::Rdata_008A75D8, field_10));
    if (At<unsigned>(self, 0x8) != NFS_OBJ(sharedNullGameKey)) {
        const unsigned handle = At<unsigned>(self, 0xc);
        if (handle != 0u) {
            unsigned char* const first = Global<unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
            void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
                first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8u, handle);
            if (pair != nullptr) {
                void* const object = At<void*>(pair, 0x4);
                if (object != nullptr) {
                    Slot<Take63b9e0Fn>(object, 0x78)(
                        object, At<unsigned>(self, 0x8));
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A765C) whose work is
// done while it is torn down: a vehicle's effect is fired.

namespace nfs::init {
namespace {
using Search63baf0Fn = void*(void* first, void* last, unsigned key);
using Find63baf0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Get63baf0Fn = void* NFS_THISCALL(void* self);
using Give63baf0Fn = void NFS_THISCALL(void* self, void* ai);
using Point63baf0Fn = const unsigned* NFS_THISCALL(void* self,
                                                   unsigned which);
using Fill63baf0Fn = void NFS_THISCALL(void* self, float* out);
using Pointer63baf0Fn = void* NFS_THISCALL(void* self, unsigned key,
                                           unsigned index);

}  // namespace

// 0x0063BAF0, 453 bytes. The simulable of the handle at +0x8 (0x0092FEB4,
// 0x0092FEBC pairs, _KeyedNode::Search) must have interfaces 0x00404040
// and 0x004040E0 (the vehicle). The vehicle's AI (0x00403700), when its
// slot 0xA0 answers an object, is handed to that object's slot 0x12C.
// The point of the first interface's slot 0xC for +0xC is taken as three
// words, the rigid body (slot 0x54) fills the velocity (its slot 0x3C),
// and the effect attribute 0xD42E792F of the vehicle's attributes (slot
// 0x48; 0x009205E0 without one) is bound (Attrib_HandleInitFromRef) and
// fired (Sim::Effect::Fire) with the object's slot 0x70 as owner and the
// word +0x4 of its slot 0x44. The base vtable 0x008A66F8 goes in on every
// path. Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63baf0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7654, __builtin_offsetof(::nfs::copy::Rdata_008A7654, field_08));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        void* const object = pair != nullptr ? At<void*>(pair, 0x4) : nullptr;
        void* const place =
            object != nullptr ? ::nfs::Named<Find63baf0Fn>(&::nfs::stl::SortedFindValue8)(
                                    At<void*>(object,
                                              0x4), CodeAddress(0x00404040u))
                              : nullptr;
        void* const vehicle =
            place != nullptr ? ::nfs::Named<Find63baf0Fn>(&::nfs::stl::SortedFindValue8)(
                                   At<void*>(object,
                                             0x4), CodeAddress(0x004040e0u))
                             : nullptr;
        if (vehicle != nullptr) {
            void* const ai = ::nfs::Named<Find63baf0Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(vehicle, 0x4), CodeAddress(0x00403700u));
            if (ai != nullptr) {
                void* const target = Slot<Get63baf0Fn>(ai, 0xa0)(ai);
                if (target != nullptr) {
                    Slot<Give63baf0Fn>(target, 0x12c)(target, ai);
                }
            }
            const unsigned* const point = Slot<Point63baf0Fn>(place, 0xc)(
                place, At<unsigned>(self, 0xc));
            unsigned position[3];
            position[0] = point[0];
            position[1] = point[1];
            position[2] = point[2];
            float velocity[3];
            void* const body = Slot<Get63baf0Fn>(object, 0x54)(object);
            Slot<Fill63baf0Fn>(body, 0x3c)(body, velocity);
            void* const attributes = Slot<Get63baf0Fn>(vehicle, 0x48)(vehicle);
            void* effect = ::nfs::CodeAt<Pointer63baf0Fn>(0x00454810u)(
                attributes, 0xd42e792fu, 0u);
            if (effect == nullptr) {
                effect = reinterpret_cast<void*>(NFS_AT(defaultAttributeValueStorage));
            }
            ::nfs::attrib::CollectionHandle bound;
            bound.InitializeFromRef(static_cast<::nfs::attrib::CollectionRef*>(effect), 0u, nullptr);
            void* const subject =
                At<void*>(Slot<Get63baf0Fn>(object, 0x44)(object), 0x4);
            void* const owner = Slot<Get63baf0Fn>(object, 0x70)(object);
            ::nfs::sim::SimEffect::Fire(
                bound.collection, reinterpret_cast<const float*>(position),
                velocity, owner, subject, nullptr, nullptr);
            ::nfs::attrib::HandleRelease(&bound);
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A7670) whose work is
// done while it is torn down: a gameplay moment is delivered at a point of
// a vehicle.

namespace nfs::init {
namespace {
// Four words passed by value, as UMath::Vector4.
struct Words63bcc0 {
    unsigned words[4];
};

using Search63bcc0Fn = void*(void* first, void* last, unsigned key);
using Find63bcc0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Flag63bcc0Fn = unsigned char NFS_THISCALL(void* self);
using Point63bcc0Fn = const unsigned* NFS_THISCALL(void* self,
                                                   unsigned which);
using Make63bcc0Fn = Words63bcc0*(Words63bcc0* out, const unsigned* point,
                                  float w);
using Hash63bcc0Fn = unsigned(const char* text);

}  // namespace

// 0x0063BCC0, 369 bytes. The simulable of the handle at +0x8 (0x0092FEB4,
// 0x0092FEBC pairs) must have interface 0x00404040 and answer its slot
// 0x24. The point of that interface's slot 0xC for +0xC is copied as
// three words and made a Vector4 with w = 1 (UMath::Vector4Make); an
// MGamePlayMoment (0x00469B90) is built from it, twice the four words at
// 0x008A2FC0, the handle and 0, takes the hash of the string at
// 0x008A7CB0 as its +0x4 and is delivered (Hermes::Message::Deliver). The
// base vtable 0x008A66F8 goes in on every path. Thiscall, no stack words,
// bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63bcc0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7664, __builtin_offsetof(::nfs::copy::Rdata_008A7664, field_0C));
    const unsigned handle = At<unsigned>(self, 0x8);
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    void* const place =
        simulable != nullptr ? ::nfs::Named<Find63bcc0Fn>(&::nfs::stl::SortedFindValue8)(
                                   At<void*>(simulable,
                                             0x4), CodeAddress(0x00404040u))
                             : nullptr;
    if (place != nullptr &&
        Slot<Flag63bcc0Fn>(simulable, 0x24)(simulable) != 0) {
        const unsigned* const point = Slot<Point63bcc0Fn>(place, 0xc)(
            place, At<unsigned>(self, 0xc));
        unsigned copy[3];
        copy[0] = point[0];
        copy[1] = point[1];
        copy[2] = point[2];
        Words63bcc0 made;
        const Words63bcc0 position =
            *::nfs::CodeAt<Make63bcc0Fn>(0x004011c0u)(&made, copy, 1.0f);
        const unsigned hash = ::nfs::Named<Hash63bcc0Fn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A7CB0)));
        Words63bcc0 zero;
        zero.words[0] = ::nfs::math::vectorConstants.zeroWords[0];
        zero.words[1] = ::nfs::math::vectorConstants.zeroWords[1];
        zero.words[2] = ::nfs::math::vectorConstants.zeroWords[2];
        zero.words[3] = ::nfs::math::vectorConstants.zeroWords[3];
        camera::GamePlayMomentMessage moment;
        auto* const built = moment.ConstructFromQuads(
            position.words, zero.words, zero.words, At<unsigned>(self, 0x8), 0u);
        built->subject = hash;
        ::nfs::Named<::nfs::frontend::Hermes_Message_DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A7688) whose work is
// done while it is torn down: the simulation time is stamped into
// 0x0090D9D4.

namespace nfs::init {
namespace {
using Search63be40Fn = void*(void* first, void* last, unsigned key);
using Word63be40Fn = unsigned NFS_THISCALL(void* self);
using Find63be40Fn = void* NFS_THISCALL(void* list, unsigned id);
using Flag63be40Fn = unsigned char NFS_THISCALL(void* self);
using Time63be40Fn = float();

}  // namespace

// 0x0063BE40, 194 bytes. The object of the handle at +0xC (0x00930514,
// 0x0093051C pairs) names through slot 0x14 a key of the pairs at
// 0x00934CE4 (count 0x00934CEC); that object's interface 0x00402830 must
// answer its slot 0x24, and then Sim::GetTime is stored as a float in
// 0x0090D9D4. The base vtable 0x008A66F8 goes in on every path. Thiscall,
// no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63be40(void* self) {
    RunTimingEventLegacy(self, TimingEventKind::Moment);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A76D0) whose work is
// done while it is torn down: a racer's vehicle is destroyed.

namespace nfs::init {
namespace {
using Search63bfa0Fn = void*(void* first, void* last, unsigned key);
using Get63bfa0Fn = void* NFS_THISCALL(void* self);
using Flag63bfa0Fn = unsigned char NFS_THISCALL(void* self);
using This63bfa0Fn = void NFS_THISCALL(void* self);
using Kind63bfa0Fn = unsigned*(unsigned* out);
using Send63bfa0Fn = void NFS_THISCALL(void* message, unsigned target);
using Info63bfa0Fn = void* NFS_THISCALL(void* self, void* simulable);
using Find63bfa0Fn = void* NFS_THISCALL(void* list, unsigned id);
using One63bfa0Fn = void NFS_THISCALL(void* self, unsigned value);
using Remove63bfa0Fn = void NFS_THISCALL(void* self, unsigned flag,
                                         void* simulable);
using Finish63bfa0Fn = void NFS_THISCALL(void* self, unsigned first,
                                         unsigned second, unsigned third,
                                         unsigned fourth);

}  // namespace

// 0x0063BFA0, 421 bytes. The simulable of the handle at +0x8
// (0x0092FEB4, 0x0092FEBC pairs) is looked up. Its owner (slot 0x20), when
// there is one, must answer slot 0x8, and runs slot 0x50 when slot 0x40
// says so. An MNotifyVehicleDestroyed (kind, 0, 0x14, 0, the simulable's
// +0x8) is sent to 0x20D60DBF. The racer's info (GRaceStatus::
// GetRacerInfo) totals the vehicle when there is one; interface 0x00403F80
// takes 1 through slot 0x4; the race status runs 0x005FF2E0 with 1 and the
// simulable. Online (0x00735620 of 0x009B0FA0) the driver is finished with
// the info's +0xC and +0x10, 0 and 9; like the original this reads the
// info without a check. In user mode 1, when the simulable's slot 0x24
// says so, a 0x10-byte event (vtable 0x008A7514, its slot 0x20 at +0x8) is
// taken from the queue at 0x00920390. The base vtable 0x008A66F8 goes in
// on every path. Thiscall, no stack words, bare `ret`; the EH frame only
// unwinds.
void NFS_THISCALL Destruct_63bfa0(void* self) {
    auto* const obj = static_cast<::nfs::init::Class_008A76D0*>(self);
    obj->field_0 = NFS_AT(rdata_008A76C4, __builtin_offsetof(::nfs::copy::Rdata_008A76C4, field_0C));
    const unsigned handle = obj->field_8;
    void* simulable = nullptr;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            simulable = At<void*>(pair, 0x4);
        }
    }
    if (simulable == nullptr) {
        obj->field_0 = NFS_AT(rdata_008A66F8);
        return;
    }
    void* const owner = Slot<Get63bfa0Fn>(simulable, 0x20)(simulable);
    if (owner != nullptr) {
        if (Slot<Flag63bfa0Fn>(owner, 0x8)(owner) == 0) {
            obj->field_0 = NFS_AT(rdata_008A66F8);
            return;
        }
        if (Slot<Flag63bfa0Fn>(owner, 0x40)(owner) != 0) {
            Slot<This63bfa0Fn>(owner, 0x50)(owner);
        }
    }
    const unsigned vehicle = At<unsigned>(simulable, 0x8);
    unsigned kind = 0u;
    ::nfs::Named<Kind63bfa0Fn>(&::nfs::message::MNotifyVehicleDestroyed__GetKind)(&kind);
    unsigned message[5];
    message[0] = kind;
    message[1] = 0u;
    message[2] = 0x14u;
    message[3] = 0u;
    message[4] = vehicle;
    ::nfs::CodeAt<Send63bfa0Fn>(0x00654af0u)(message, 0x20d60dbfu);

    void* const info = ::nfs::CodeAt<Info63bfa0Fn>(0x005e8b20u)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), simulable);
    if (info != nullptr) {
        ::nfs::CodeAt<This63bfa0Fn>(0x006002c0u)(info);
    }
    void* const face = ::nfs::Named<Find63bfa0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simulable, 0x4), CodeAddress(0x00403f80u));
    if (face != nullptr) {
        Slot<One63bfa0Fn>(face, 0x4)(face, 1u);
    }
    ::nfs::CodeAt<Remove63bfa0Fn>(0x005ff2e0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                               1u, simulable);
    void* const online = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    if (::nfs::CodeAt<Flag63bfa0Fn>(0x00735620u)(online) != 0) {
        ::nfs::CodeAt<Finish63bfa0Fn>(0x00755140u)(
            online, At<unsigned>(info, 0xc), At<unsigned>(info, 0x10), 0u,
            9u);
    }
    if (::nfs::sim::SimulationWorld::UserMode() == 1 &&
        Slot<Flag63bfa0Fn>(simulable, 0x24)(simulable) != 0) {
        const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
        Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x10u;
        if (address != 0u) {
            void* const event = reinterpret_cast<void*>(address);
            void* const made = Slot<Get63bfa0Fn>(simulable, 0x20)(simulable);
            At<unsigned>(event, 0x4) = 0x10u;
            At<unsigned>(event, 0x0) = NFS_AT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14));
            At<void*>(event, 0x8) = made;
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63c150Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63c150Fn = void* NFS_THISCALL(void* list, unsigned id);
using Owner63c150Fn = void* NFS_THISCALL(void* self);
using Ask63c150Fn = bool NFS_THISCALL(void* self);
using Call63c150Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0063C150, 180 bytes. Destructor: the vtable 0x008A76EC goes in first,
// and with a handle at +0x8 its simulable (pairs 0x0092FEB4, count
// 0x0092FEBC) is asked through slot 0x2C for an owner, whose list finds
// interface 0x006200D0; when its slot 0x40 answers true (`test al,al`),
// slot 0x50 is called. The base vtable 0x008A66F8 goes in last. Thiscall,
// no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63c150(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A76D8, __builtin_offsetof(::nfs::copy::Rdata_008A76D8, field_14));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const owner = Slot<Owner63c150Fn>(sim, 0x2c)(sim);
                if (owner != nullptr) {
                    void* const face =
                        ::nfs::Named<Find63c150Fn>(&::nfs::stl::SortedFindValue8)(
                            At<void*>(owner, 0x4), CodeAddress(0x006200d0u));
                    if (face != nullptr &&
                        Slot<Ask63c150Fn>(face, 0x40)(face)) {
                        Slot<Call63c150Fn>(face, 0x50)(face);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63c210Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63c210Fn = void* NFS_THISCALL(void* list, unsigned id);
using Call63c210Fn = void NFS_THISCALL(void* self);
using Owner63c210Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x0063C210, 181 bytes. Destructor: the vtable 0x008A7704 goes in first,
// and with a handle at +0x8 its simulable (pairs 0x00930514, count
// 0x0093051C) is asked for interface 0x00620FE0, whose slot 0x10 is called.
// Without that interface, the simulable's slot 0x20 is asked twice; when
// it answers, its list finds interface 0x004040E0, and slot 0x80 of that is
// called. The base vtable 0x008A66F8 goes in last. Thiscall, no stack
// words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_63c210(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A76F4, __builtin_offsetof(::nfs::copy::Rdata_008A76F4, field_10));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = Global<unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find63c210Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00620fe0u));
                if (face != nullptr) {
                    Slot<Call63c210Fn>(face, 0x10)(face);
                } else if (Slot<Owner63c210Fn>(sim, 0x20)(sim) != nullptr) {
                    void* const owner = Slot<Owner63c210Fn>(sim, 0x20)(sim);
                    void* const other =
                        ::nfs::Named<Find63c210Fn>(&::nfs::stl::SortedFindValue8)(
                            At<void*>(owner, 0x4), CodeAddress(0x004040e0u));
                    if (other != nullptr) {
                        Slot<Call63c210Fn>(other, 0x80)(other);
                    }
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A6874) whose work is
// done while it is torn down: the first player's vehicle is set going.

namespace nfs::init {
namespace {
using Get640250Fn = void* NFS_THISCALL(void* self);
using Find640250Fn = void* NFS_THISCALL(void* list, unsigned id);
using Flag640250Fn = unsigned char NFS_THISCALL(void* self);
using One640250Fn = void NFS_THISCALL(void* self, unsigned value);
using Two640250Fn = void NFS_THISCALL(void* self, unsigned value,
                                      float amount);

}  // namespace

// 0x00640250, 239 bytes. Outside user mode 0 (Sim::GetUserMode) nothing
// happens. Otherwise slot 0x4 of the first player (0x0092D87C, count at
// 0x0092D884; with no players the original reads the vtable of a null
// pointer, and so does this) gives a simulable whose interfaces 0x00403770
// and 0x004039E0 must both be there; when the first answers its slot 0xC,
// it takes 0 through slot 0x10, and the second takes 1 through slot 0xC and
// (3, 1.0f) through slot 0x10. The base vtable 0x008A66F8 goes in on every
// path. Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_640250(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6864, __builtin_offsetof(::nfs::copy::Rdata_008A6864, field_10));
    if (::nfs::sim::SimulationWorld::UserMode() == 0) {
        void* player = ::nfs::Opaque(static_cast<void*>(nullptr));
        if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
            player = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        }
        void* const simulable = Slot<Get640250Fn>(player, 0x4)(player);
        if (simulable != nullptr) {
            void* const input = ::nfs::Named<Find640250Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(simulable, 0x4), CodeAddress(0x00403770u));
            if (input != nullptr) {
                void* const engine = ::nfs::Named<Find640250Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(simulable, 0x4), CodeAddress(0x004039e0u));
                if (engine != nullptr &&
                    Slot<Flag640250Fn>(input, 0xc)(input) != 0) {
                    Slot<One640250Fn>(input, 0x10)(input, 0u);
                    Slot<One640250Fn>(engine, 0xc)(engine, 1u);
                    Slot<Two640250Fn>(engine, 0x10)(engine, 3u, 1.0f);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search640340Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find640340Fn = void* NFS_THISCALL(void* list, unsigned id);
using Plain640340Fn = void NFS_THISCALL(void* self);
using Get640340Fn = unsigned NFS_THISCALL(void* self);
using Set640340Fn = void NFS_THISCALL(void* self, int which, unsigned value);

}  // namespace

// 0x00640340, 194 bytes. Destructor of an event (vtable 0x008A6890) whose
// work is done while it is torn down: the simulable of the handle at +0x8
// (pairs 0x0092FEB4, count 0x0092FEBC) finds interface 0x004038E0, runs
// its slot 0x20, and hands its slot 0x18 (0, v), where v is slot 0x4 of
// the first entry of the list at 0x0092D87C -- or of null when the count
// at 0x0092D884 is nought, which the original dereferences all the same
// (0x006403C4). The base vtable 0x008A66F8 goes in on every path.
// Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_640340(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A687C, __builtin_offsetof(::nfs::copy::Rdata_008A687C, field_14));
    const unsigned handle = At<unsigned>(self, 0x8);
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find640340Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x004038e0u));
                if (face != nullptr) {
                    Slot<Plain640340Fn>(face, 0x20)(face);
                    void* entry = ::nfs::Opaque<void*>(nullptr);
                    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
                        entry = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
                    }
                    const unsigned value =
                        Slot<Get640340Fn>(entry, 0x4)(entry);
                    Slot<Set640340Fn>(face, 0x18)(face, 0, value);
                }
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005DBEF0, thiscall, bare `ret`: GRaceStatus::GetRacerCount.
// 0x006DFAF0, cdecl, no stack words.
using Treatment640410Fn = void*();
// 0x0073DEF0, thiscall, `ret 0x4`: IVisualTreatment::TriggerPulse.
using Pulse640410Fn = void NFS_THISCALL(void* self, int value);
// 0x004B9080, cdecl, three stack words: SetSoundControlState.
using Control640410Fn = void(unsigned char enable, int bit,
                             const char* name);

}  // namespace

// 0x00640410, 166 bytes. Destructor: the vtable 0x008A68E8 goes in first.
// With at most one at 0x0092D854 (signed, `jg`), a non-empty list at
// 0x0092D87C (count 0x0092D884) whose first word is set, and exactly two
// racers (0x005DBEF0 on 0x0091E000): the visual treatment (0x006DFAF0),
// when there is one, is pulsed with zero; and with the sound owner at
// 0x00911FA8, its +0xC byte is set and the ECameraPhotoFinish state
// (0x008A68F0) goes off on channel bit 1. The base
// vtable 0x008A66F8 goes in last. Thiscall, no stack words, bare `ret`;
// the EH frame only unwinds.
void NFS_THISCALL Destruct_640410(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A68D4, __builtin_offsetof(::nfs::copy::Rdata_008A68D4, field_14));
    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count))) <= 1 && Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u &&
        *Global<unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) != 0u &&
        ::nfs::race::RaceStatus::ReadRacerCount(static_cast<const ::nfs::race::RaceStatus*>(
            Global<void*>(::nfs::race::PublishedRaceStatus::Address()))) == 2) {
        void* const treatment =
            ::nfs::CodeAt<Treatment640410Fn>(0x006dfaf0u)();
        if (treatment != nullptr) {
            ::nfs::CodeAt<Pulse640410Fn>(0x0073def0u)(treatment, 0);
        }
        void* const owner = NFS_OBJ(bss_00911FA8, .field_00);
        if (owner != nullptr) {
            At<unsigned char>(owner, 0xc) = 1u;
            ::nfs::audio::SoundChannelFlags::Apply(
                0u, 1, reinterpret_cast<const char*>(NFS_AT(rdata_008A68F0)));
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x0064C590, cdecl, two stack words, bare
// `ret`: scales the three floats behind the pointer into slot `index` of
// the table at 0x00925AA0.
using Set6404c0Fn = void(int index, const unsigned* vector);

}  // namespace

// 0x006404C0, 140 bytes. Destructor: the vtable 0x008A6904 goes in first.
// With at most one at 0x0092D854 (signed, `jg`) and a non-empty list at
// 0x0092D87C (count 0x0092D884) whose first word is set, 0x0064C590 takes
// slot zero and the local vector (0.2f, 0, 0.3f), written as the words the
// original stores. The base vtable 0x008A66F8 goes in last. Thiscall, no
// stack words, bare `ret`; the EH frame only unwinds, and the 16-byte
// alignment of the frame is not reproduced.
void NFS_THISCALL Destruct_6404c0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A68F0, __builtin_offsetof(::nfs::copy::Rdata_008A68F0, field_14));
    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count))) <= 1 && Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u &&
        *Global<unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) != 0u) {
        const unsigned vector[3] = {0x3e4ccccdu, 0u, 0x3e99999au};
        ::nfs::CodeAt<Set6404c0Fn>(0x0064c590u)(0, vector);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


}  // namespace

// 0x00640550, 126 bytes. Destructor: the vtable 0x008A6958 goes in first.
// With at most one at 0x0092D854 (signed, `jg`) and a non-empty list at
// 0x0092D87C (count 0x0092D884) whose first word is set, the object at
// 0x008EE320 takes the words at +0x8 and +0xC through 0x0046E2D0, and
// 0x00479EB0 takes one and "CDActionIce" (0x00894CBC). The base vtable
// 0x008A66F8 goes in last. Thiscall, no stack words, bare `ret`; the EH
// frame only unwinds.
void NFS_THISCALL Destruct_640550(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6948, __builtin_offsetof(::nfs::copy::Rdata_008A6948, field_10));
    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count))) <= 1 && Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u &&
        *Global<unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) != 0u) {
        ::nfs::camera::ICEManager::SetPlaybackNamesEntry(
            reinterpret_cast<::nfs::camera::ICEManager*>(NFS_AT(iceManagerStorage)),
            reinterpret_cast<const char*>(At<unsigned>(self, 0x8)),
            reinterpret_cast<const char*>(At<unsigned>(self, 0xc)));
        ::nfs::camera::SendCameraDirectorShot(
            1, reinterpret_cast<const char*>(NFS_AT(rdata_00894CBC)));
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find6407d0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Owner6407d0Fn = void* NFS_THISCALL(void* self);
using Fire6407d0Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x006407D0, 155 bytes. Destructor: the vtable 0x008A6B70 goes in first.
// With a non-empty list at 0x0092D87C (count 0x0092D884) whose first entry
// is set, that entry's slot 0x20 is asked twice; when it answers, its list
// finds interface 0x005659C0, whose slot 0x14 takes the word at +0x8. The
// base vtable 0x008A66F8 goes in last. Thiscall, no stack words, bare
// `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_6407d0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6B64, __builtin_offsetof(::nfs::copy::Rdata_008A6B64, field_0C));
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        void* const entry = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        if (entry != nullptr &&
            Slot<Owner6407d0Fn>(entry, 0x20)(entry) != nullptr) {
            void* const owner = Slot<Owner6407d0Fn>(entry, 0x20)(entry);
            void* const face = ::nfs::Named<Find6407d0Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(owner, 0x4), CodeAddress(0x005659c0u));
            if (face != nullptr) {
                Slot<Fire6407d0Fn>(face, 0x14)(face, At<unsigned>(self, 0x8));
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find640870Fn = void* NFS_THISCALL(void* list, unsigned id);
using Owner640870Fn = void* NFS_THISCALL(void* self);
using Fire640870Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00640870, 151 bytes. Destructor: the vtable 0x008A6B90 goes in first.
// With a non-empty list at 0x0092D87C (count 0x0092D884) whose first entry
// is set, that entry's slot 0x20 is asked twice; when it answers, its list
// finds interface 0x005659C0, whose slot 0x18 is called. The base vtable
// 0x008A66F8 goes in last. Thiscall, no stack words, bare `ret`; the EH
// frame only unwinds.
void NFS_THISCALL Destruct_640870(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6B78, __builtin_offsetof(::nfs::copy::Rdata_008A6B78, field_18));
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        void* const entry = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        if (entry != nullptr &&
            Slot<Owner640870Fn>(entry, 0x20)(entry) != nullptr) {
            void* const owner = Slot<Owner640870Fn>(entry, 0x20)(entry);
            void* const face = ::nfs::Named<Find640870Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(owner, 0x4), CodeAddress(0x005659c0u));
            if (face != nullptr) {
                Slot<Fire640870Fn>(face, 0x18)(face);
            }
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A6CDC) whose work is
// done while it is torn down: the first player is shown a translated
// message.

namespace nfs::init {
namespace {
using Get6409a0Fn = void* NFS_THISCALL(void* self);
using Find6409a0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Text6409a0Fn = const char*(unsigned hash);
using Show6409a0Fn = void NFS_THISCALL(void* self, const char* text,
                                       unsigned second, unsigned third,
                                       unsigned fourth, unsigned fifth,
                                       unsigned sixth);

// The first player (0x0092D87C, count at 0x0092D884), or a null pointer
// whose vtable the original reads all the same.
void* FirstPlayer6409a0() {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        return *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    }
    return ::nfs::Opaque(static_cast<void*>(nullptr));
}

}  // namespace

// 0x006409A0, 221 bytes. When slot 0x20 of the first player answers, it is
// asked again (the player is looked up again as well) and the
// IGenericMessage handle (0x005650B0) of the answer shows through slot 0x4
// the translated 0xEE236ED9 with 0, 0x5230FAF6, 0, 0 and 5; like the
// original, the second answer is not checked. The base vtable 0x008A66F8
// goes in on every path. Thiscall, no stack words, bare `ret`; the EH frame
// only unwinds.
void NFS_THISCALL Destruct_6409a0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6CCC, __builtin_offsetof(::nfs::copy::Rdata_008A6CCC, field_10));
    void* const player = FirstPlayer6409a0();
    if (Slot<Get6409a0Fn>(player, 0x20)(player) != nullptr) {
        void* const again = FirstPlayer6409a0();
        void* const object = Slot<Get6409a0Fn>(again, 0x20)(again);
        void* const message = ::nfs::Named<Find6409a0Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x005650b0u));
        if (message != nullptr) {
            const char* const text =
                ::nfs::CodeAt<Text6409a0Fn>(0x0056bc60u)(0xee236ed9u);
            Slot<Show6409a0Fn>(message, 0x4)(message, text, 0u, 0x5230faf6u,
                                              0u, 0u, 5u);
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

// zMain.obj: the destructor of an event (vtable 0x008A6DCC) whose work is
// done while it is torn down: a racer's message is shown to the others.

namespace nfs::init {
namespace {
using Print640b70Fn = int(char* out, int size, const char* format, ...);
using Get640b70Fn = void* NFS_THISCALL(void* self);
using Search640b70Fn = void*(void* first, void* last, unsigned key);
using Find640b70Fn = void* NFS_THISCALL(void* list, unsigned id);
using Show640b70Fn = void NFS_THISCALL(void* self, const char* text,
                                       unsigned a, unsigned b, unsigned c,
                                       unsigned d, unsigned e);

// The simulable of a handle (0x0092FEB4, 0x0092FEBC pairs), or null.
void* Simulable640b70(unsigned handle) {
    if (handle == 0u) {
        return nullptr;
    }
    unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
    return pair != nullptr ? At<void*>(pair, 0x4) : nullptr;
}

}  // namespace

// 0x00640B70, 423 bytes. Only while the race has no winner
// (GRaceStatus::GetWinningPlayerInfo of 0x0091E000): the localized string
// 0xC83F7261 is printed through "%s" into a 0x40-byte format, which in
// turn formats the name at +0x8 of the racer (+0x8). Every listed
// simulable (0x0092D84C, 0x0092D854) whose slot 0x4 is not the racer's own
// simulable (handle at +0x0 of the racer) shows the text through slot 0x4
// of its owner's interface 0x005650B0 with 0, 0x8AB83EDB, 0, 0, 5; the
// next simulable is found again after the current by value. The base
// vtable 0x008A66F8 goes in on every path. Thiscall, no stack words, bare
// `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_640b70(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6DC0, __builtin_offsetof(::nfs::copy::Rdata_008A6DC0, field_0C));
    if (::nfs::race::RaceStatus::FindWinningPlayerInfo(
            static_cast<::nfs::race::RaceStatus*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()))) == nullptr) {
        char format[0x40];
        char text[0x40];
        const char* const localized =
            ::nfs::frontend::language::LookupText(0xc83f7261u);
        ::nfs::Named<Print640b70Fn>(&::nfs::memory::Format_4647e0)(
            format, 0x40, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
            localized);
        void* const racer = At<void*>(self, 0x8);
        ::nfs::Named<Print640b70Fn>(&::nfs::memory::Format_4647e0)(text, 0x40, format,
                                                  At<void*>(racer, 0x8));
        void* entry = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count))) != 0u
                          ? *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)))
                          : nullptr;
        while (entry != nullptr) {
            void* const mine = Slot<Get640b70Fn>(entry, 0x4)(entry);
            if (mine != Simulable640b70(At<unsigned>(At<void*>(self, 0x8),
                                                     0x0))) {
                void* const owner = Slot<Get640b70Fn>(entry, 0x20)(entry);
                void* const sink = ::nfs::Named<Find640b70Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(owner, 0x4), CodeAddress(0x005650b0u));
                if (sink != nullptr) {
                    Slot<Show640b70Fn>(sink, 0x4)(sink, text, 0u,
                                                  0x8ab83edbu, 0u, 0u, 5u);
                }
            }
            // The entry as the list holds it: its base when the interface
            // at +0x8 is not null.
            const unsigned address = reinterpret_cast<unsigned>(entry);
            void* const key = address + 8u != 0u ? entry : nullptr;
            void** cell = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
            void** const end = cell + Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)));
            while (cell != end && *cell != key) {
                ++cell;
            }
            if (cell == end || ++cell == end) {
                break;
            }
            entry = *cell;
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00620290, nfs::init::Destroy_620290);
NFS_DIAGNOSTIC_CODE(0x00620290, nfs::init::Destroy_620290);
NFS_BIND_CODE(0x00620930, nfs::init::Destroy_620930);
NFS_DIAGNOSTIC_CODE(0x00620930, nfs::init::Destroy_620930);
NFS_BIND_CODE(0x00621220, nfs::init::Destroy_621220);
NFS_DIAGNOSTIC_CODE(0x00621220, nfs::init::Destroy_621220);
NFS_BIND_CODE(0x00621290, nfs::init::Destroy_621290);
NFS_DIAGNOSTIC_CODE(0x00621290, nfs::init::Destroy_621290);
NFS_BIND_CODE(0x00621490, nfs::init::Destroy_621490);
NFS_DIAGNOSTIC_CODE(0x00621490, nfs::init::Destroy_621490);
NFS_BIND_CODE(0x00638c90, nfs::init::Destruct_638c90);
NFS_DIAGNOSTIC_CODE(0x00638c90, nfs::init::Destruct_638c90);
NFS_BIND_CODE(0x00638da0, nfs::init::Destruct_638da0);
NFS_DIAGNOSTIC_CODE(0x00638da0, nfs::init::Destruct_638da0);
NFS_BIND_CODE(0x00638f00, nfs::init::Destruct_638f00);
NFS_DIAGNOSTIC_CODE(0x00638f00, nfs::init::Destruct_638f00);
NFS_BIND_CODE(0x00639c70, nfs::init::Destruct_639c70);
NFS_DIAGNOSTIC_CODE(0x00639c70, nfs::init::Destruct_639c70);
NFS_BIND_CODE(0x0063a320, nfs::init::Destruct_63a320);
NFS_DIAGNOSTIC_CODE(0x0063a320, nfs::init::Destruct_63a320);
NFS_BIND_CODE(0x0063a600, nfs::init::Destruct_63a600);
NFS_DIAGNOSTIC_CODE(0x0063a600, nfs::init::Destruct_63a600);
NFS_BIND_CODE(0x0063a720, nfs::init::Destruct_63a720);
NFS_DIAGNOSTIC_CODE(0x0063a720, nfs::init::Destruct_63a720);
NFS_BIND_CODE(0x0063a7f0, nfs::init::Destruct_63a7f0);
NFS_DIAGNOSTIC_CODE(0x0063a7f0, nfs::init::Destruct_63a7f0);
NFS_BIND_CODE(0x0063a890, nfs::init::Destruct_63a890);
NFS_DIAGNOSTIC_CODE(0x0063a890, nfs::init::Destruct_63a890);
NFS_BIND_CODE(0x0063a940, nfs::init::Destruct_63a940);
NFS_DIAGNOSTIC_CODE(0x0063a940, nfs::init::Destruct_63a940);
NFS_BIND_CODE(0x0063af20, nfs::init::Destruct_63af20);
NFS_DIAGNOSTIC_CODE(0x0063af20, nfs::init::Destruct_63af20);
NFS_BIND_CODE(0x0063b000, nfs::init::Destruct_63b000);
NFS_DIAGNOSTIC_CODE(0x0063b000, nfs::init::Destruct_63b000);
NFS_BIND_CODE(0x0063b120, nfs::init::Destruct_63b120);
NFS_DIAGNOSTIC_CODE(0x0063b120, nfs::init::Destruct_63b120);
NFS_BIND_CODE(0x0063b9e0, nfs::init::Destruct_63b9e0);
NFS_DIAGNOSTIC_CODE(0x0063b9e0, nfs::init::Destruct_63b9e0);
NFS_BIND_CODE(0x0063baf0, nfs::init::Destruct_63baf0);
NFS_DIAGNOSTIC_CODE(0x0063baf0, nfs::init::Destruct_63baf0);
NFS_BIND_CODE(0x0063bcc0, nfs::init::Destruct_63bcc0);
NFS_DIAGNOSTIC_CODE(0x0063bcc0, nfs::init::Destruct_63bcc0);
NFS_BIND_CODE(0x0063be40, nfs::init::Destruct_63be40);
NFS_DIAGNOSTIC_CODE(0x0063be40, nfs::init::Destruct_63be40);
NFS_BIND_CODE(0x0063bfa0, nfs::init::Destruct_63bfa0);
NFS_DIAGNOSTIC_CODE(0x0063bfa0, nfs::init::Destruct_63bfa0);
NFS_BIND_CODE(0x0063c150, nfs::init::Destruct_63c150);
NFS_DIAGNOSTIC_CODE(0x0063c150, nfs::init::Destruct_63c150);
NFS_BIND_CODE(0x0063c210, nfs::init::Destruct_63c210);
NFS_DIAGNOSTIC_CODE(0x0063c210, nfs::init::Destruct_63c210);
NFS_BIND_CODE(0x00640250, nfs::init::Destruct_640250);
NFS_DIAGNOSTIC_CODE(0x00640250, nfs::init::Destruct_640250);
NFS_BIND_CODE(0x00640340, nfs::init::Destruct_640340);
NFS_DIAGNOSTIC_CODE(0x00640340, nfs::init::Destruct_640340);
NFS_BIND_CODE(0x00640410, nfs::init::Destruct_640410);
NFS_DIAGNOSTIC_CODE(0x00640410, nfs::init::Destruct_640410);
NFS_BIND_CODE(0x006404c0, nfs::init::Destruct_6404c0);
NFS_DIAGNOSTIC_CODE(0x006404c0, nfs::init::Destruct_6404c0);
NFS_BIND_CODE(0x00640550, nfs::init::Destruct_640550);
NFS_DIAGNOSTIC_CODE(0x00640550, nfs::init::Destruct_640550);
NFS_BIND_CODE(0x006407d0, nfs::init::Destruct_6407d0);
NFS_DIAGNOSTIC_CODE(0x006407d0, nfs::init::Destruct_6407d0);
NFS_BIND_CODE(0x00640870, nfs::init::Destruct_640870);
NFS_DIAGNOSTIC_CODE(0x00640870, nfs::init::Destruct_640870);
NFS_BIND_CODE(0x006409a0, nfs::init::Destruct_6409a0);
NFS_DIAGNOSTIC_CODE(0x006409a0, nfs::init::Destruct_6409a0);
NFS_BIND_CODE(0x00640b70, nfs::init::Destruct_640b70);
NFS_DIAGNOSTIC_CODE(0x00640b70, nfs::init::Destruct_640b70);
