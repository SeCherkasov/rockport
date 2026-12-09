#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/memory/pools/fast_memory.h"
#include "game/attrib/database/database.h"
#include "game/sim/object_lists.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/sim/object.h"
#include "game/containers/linked_list.h"
#include "game/sim/attachments.h"
#include "game/world/legacy/wworldpos.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/physics/physicsobject.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

#include "game/car/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x006EE860, the shared Sim::Object constructor. Thiscall, one unsigned
// stack word, `ret 0x4`; answers `this`, dropped here. Builds the list at
// +0x10 with capacity kind + 2.

// 0x0067E880, ours (array/constructbound.cpp, ConstructBound<C_67e880>) --
// CodeAt. Thiscall, one stack argument, `ret 0x4`.
using BoundCtorFn = void* NFS_THISCALL(void* self, void* container);

// 0x005D7930, ours (stl/sortedmap.cpp, SortedInsert8) -- CodeAt. Thiscall,
// two stack arguments, `ret 0x8`. The key is a code address: these maps are
// keyed by the address of the routine that services the entry.
using InsertFn = void* NFS_THISCALL(void* self, unsigned key,
                                    const void* value);

// 0x0067A5E0, ours (array/pushkey.cpp, AddKey<0x510, Reserve_6749E0, 0xA20>)
// -- CodeAt. Thiscall, one stack argument, `ret 0x4`. The registry it appends
// to is the global object at 0x00934D90.
using RegisterFn = void NFS_THISCALL(void* registry, void* object);

// 0x00675650, 0x00675A10, 0x00674A50 and 0x00478EC0 -- all ours
// (msvc/nodes.cpp and msvc/tree.cpp) -- CodeAt. Cdecl with no arguments and a
// bare `ret`: each allocates a node out of the fast pool and links it to
// itself. Every call site sets ecx first (`mov ecx,edi` at 0x00686845), and
// none of the four reads it -- all four write ecx with `mov ecx,0x925b30`
// before any read -- so there is no object and the convention is cdecl.
using MakeNodeFn = void*();

// 0x005D29D0, ours (memory/fastmem.cpp, FastMemAlloc) -- CodeAt. Thiscall on
// the pool at 0x00925B30, two stack arguments, `ret 0x8`.

// 0x00449320, ours (world/reset14.cpp, Construct_449320) -- CodeAt.
// Thiscall, one stack argument, `ret 0x4`. The argument is stored whole at
// +0x34 of the block; the original hands it the word 0x3CCCCCCD, which is
// 0.025f.
using BlockCtorFn = ::nfs::world::Construct_449320Fn;

// 0x00454640 and 0x005CC240, ours (core/hash.cpp, HashString) -- CodeAt.
// Cdecl, one stack argument, bare `ret`. Two copies of one function; the
// original reaches each from its own place and so do we.
using HashFn = unsigned(const char* text);

// 0x006EE9B0 -- NOT ours. Thiscall, four stack arguments, `ret 0x10`. It
// registers a named task and answers the handle. The name arrives by address
// (see the slot idiom above); the second argument is the word 0x3F800000,
// which is 1.0f, and it travels four bytes wide whichever type names it.

// 0x006FBED0 -- NOT ours. Cdecl, one stack argument, bare `ret`.
using PublishFn = void(void* owner);

// The class every listener carries while its own constructor body runs,
// before the finished class is written over it.
constexpr auto kListenerUnderConstruction = NFS_DATA_LOCATION(sharedUnitAndBaseInterface, 0x4);

// 0x008918C0, the name of the task both constructors register.
inline const char* TaskName() {
    return reinterpret_cast<const char*>(NFS_AT(physicsTaskName));
}

// The registry the object files itself into.
inline void* Registry() {
    return &::nfs::sim::VehicleListStorage();
}

inline void* Pool() {
    return reinterpret_cast<void*>(NFS_AT(fastMemoryPool));
}

// The container the listeners are filed into: this object, sixteen bytes in.
// The original guards the adjustment against a null `this` (`cmp esi,ebx`,
// `je` at 0x006867B7 and 0x006883F5) the way MSVC guards every cast to a base
// that is not at offset zero. It cannot fire on a constructor, and it is kept
// because leaving it out would be a difference we did not measure.
inline void* Container(void* self) {
    if (self == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(self) + 0x10;
}

inline void FileListener(void* container, unsigned key, void* listener) {
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(container, key, listener);
}

}  // namespace

void PhysicsObject::ConstructPhysicsInterfaces(void* self) {
    // 0x006867C6 / 0x0068841C. The sub-object at +0x2C, bound to the
    // container.
    ::nfs::CodeAt<BoundCtorFn>(0x0067e880u)(
        static_cast<unsigned char*>(self) + 0x2c, Container(self));

    // 0x006867CF / 0x00688425. Listener at +0x38, serviced by 0x004039D0.
    {
        void* const container = Container(self);
        void* const listener = static_cast<unsigned char*>(self) + 0x38;
        At<unsigned>(self, 0x38) = NFS_LOCATION_ADDRESS(kListenerUnderConstruction);
        At<void*>(self, 0x3c) = container;
        FileListener(container, CodeAddress(0x4039d0u), listener);
        At<unsigned>(self, 0x38) = NFS_AT(physicsObjectSecondaryDispatch);
    }

    // 0x006867FE / 0x00688454. Listener at +0x40, serviced by 0x00402820.
    {
        void* const container = Container(self);
        void* const listener = static_cast<unsigned char*>(self) + 0x40;
        At<unsigned>(self, 0x40) = NFS_LOCATION_ADDRESS(kListenerUnderConstruction);
        At<void*>(self, 0x44) = container;
        FileListener(container, CodeAddress(0x402820u), listener);
        At<unsigned>(self, 0x40) = NFS_AT(registeredInterfaceBaseDispatch);
    }

    // 0x0068682D / 0x00688483. The object files itself into the registry, and
    // clears the byte at +0x48 on the way.
    At<unsigned char>(self, 0x48) = 0;
    ::nfs::CodeAt<RegisterFn>(0x0067a5e0u)(Registry(), self);

    // 0x00686842 / 0x00688498. The first list head.
    At<void*>(self, 0x50) = ::nfs::containers::NodeList::CreateSentinel(0xcu);
    At<int>(self, 0x54) = 0;

    // 0x00686864 / 0x006884BA. This level's own class words, over every word
    // the bases wrote. The original writes them here, between pushing the
    // allocation size and making the call, because the registers are free.
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008AA518, 0x98);
    At<unsigned>(self, 0x08) = NFS_AT(rdata_008AA518, 0x90);
    At<unsigned>(self, 0x2c) = NFS_AT(rdata_008AA518);
    At<unsigned>(self, 0x38) = NFS_AT(physicsObjectInterfaceTables, 0x1c);
    At<unsigned>(self, 0x40) = NFS_AT(physicsObjectInterfaceTables);

}

void PhysicsObject::InitializePhysicsStorage(void* self, void* collection,
                                              void* carried_5c, void* carried_60) {
    // 0x00686857 / 0x006884AD. A 0x3C-byte block, carrying 0.1f. The original
    // skips the constructor when the pool answers nothing and stores null,
    // which is why the guard is here rather than inside.
    {
        void* block = ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), 0x3cu, nullptr);
        if (block != nullptr) {
            ::nfs::Named<BlockCtorFn>(&::nfs::world::Construct_449320)(block, 0x3ccccccdu);
        } else {
            block = nullptr;
        }
        At<void*>(self, 0x58) = block;
    }

    // 0x006868A7 / 0x006884F5. The two carried words and the handle.
    At<void*>(self, 0x5c) = carried_5c;
    At<void*>(self, 0x60) = carried_60;
    auto* const physicsObject = static_cast<PhysicsObject*>(self);
    physicsObject->attributes.Initialize(static_cast<attrib::Collection*>(collection), 0, nullptr);

    // 0x006868DF / 0x00688514. The owner word with bit 24 set, and the four
    // fields cleared around it.
    At<int>(self, 0x78) = 0;
    physicsObject->field_80 = nullptr;
    physicsObject->field_84 = nullptr;
    At<int>(self, 0x88) = 0;
    // The owner word is written here and overwritten as a pointer below, so
    // the two accesses share a place under two types.
    ::nfs::StoreWord(self, 0x8c, At<unsigned>(self, 0x34) | 0x1000000u);

}

void PhysicsObject::InitializePhysicsObservers(void* self, void* override_8c) {
    auto* const physicsObject = static_cast<PhysicsObject*>(self);
    // 0x006868E7 / 0x0068851C. The second list head. The node is written back
    // and read again three times, exactly as the original does -- the three
    // self-links each start from a fresh `mov eax,[edi+4]`.
    {
        void* const head = static_cast<unsigned char*>(self) + 0x90;
        At<void*>(head, 0x4) = ::nfs::Named<MakeNodeFn>(&::nfs::containers::AllocateSentinel_675a10)();
        At<unsigned char>(At<void*>(head, 0x4), 0x15) = 1;
        At<void*>(At<void*>(head, 0x4), 0x4) = At<void*>(head, 0x4);
        At<void*>(At<void*>(head, 0x4), 0x0) = At<void*>(head, 0x4);
        At<void*>(At<void*>(head, 0x4), 0x8) = At<void*>(head, 0x4);
        At<int>(head, 0x8) = 0;
    }

    // 0x0068692F / 0x00688564. The third list head.
    physicsObject->field_a0 = static_cast<::nfs::car::PhysicsObjectObserverNode*>(
        ::nfs::containers::NodeList::CreateSentinel(0xcu));
    At<int>(self, 0xa4) = 0;

    // 0x00686947 / 0x0068857C. A 0x14-byte record pointing back at the second
    // listener. Its +0x04 is left as the pool handed it over: the original
    // computes the address (`lea ecx,[edi+4]`) only to satisfy the calling
    // sequence of a routine that ignores it.
    {
        void* record = ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), 0x14u, nullptr);
        if (record != nullptr) {
            At<unsigned>(record, 0x0) = NFS_AT(attachmentObserverBaseDispatch);
            At<void*>(record, 0x8) = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
            At<int>(record, 0xc) = 0;
            At<void*>(record, 0x10) = static_cast<unsigned char*>(self) + 0x40;
        } else {
            record = nullptr;
        }
        physicsObject->field_a8 = static_cast<::nfs::sim::SimAttachments*>(record);
    }

    // 0x00686983 / 0x006885B8. The caller may override the owner word.
    if (override_8c != nullptr) {
        At<void*>(self, 0x8c) = override_8c;
    }
}

// Keep the incoming raw words and the full original storage pointer reply.
void* NFS_THISCALL PhysicsObject::InitializeFromNames(
    void* self, const char* class_name, const char* collection_name,
    void* carried_5c, void* carried_60, void* override_8c) {
    ::nfs::sim::SimObject::Initialize(self, 0xdu);

    // 0x006868B7..0x006868D3. The collection is looked up by the two names.
    // The original hashes the collection name first and the class name second;
    // the hash is pure, so the order does not affect the lookup.
    attrib::Collection* const collection = attrib::Database::FindCollectionOrDefault(
        ::nfs::Named<HashFn>(&::nfs::HashString)(class_name),
        ::nfs::Named<HashFn>(&::nfs::HashString)(collection_name));

    ConstructPhysicsInterfaces(self);
    InitializePhysicsStorage(self, collection, carried_5c, carried_60);
    InitializePhysicsObservers(self, override_8c);

    // 0x0068699E..0x006869C2. The task, named by the address of its hash.
    {
        const unsigned name_hash = ::nfs::Named<HashFn>(&::nfs::HashString)(TaskName());
        At<void*>(self, 0x7c) = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&name_hash, 1.0f, nullptr, nullptr);
    }

    // 0x006869C5. The owner is told the object exists.
    ::nfs::CodeAt<PublishFn>(0x006fbed0u)(At<void*>(self, 0x34));
    return self;
}

void* NFS_THISCALL PhysicsObject::InitializeFromRecord(
    void* self, void* record, void* carried_5c, void* override_8c, int kind) {
    ::nfs::sim::SimObject::Initialize(self, static_cast<unsigned>(kind) + 3u);

    void* const collection = At<void*>(record, 0x4);
    ConstructPhysicsInterfaces(self);
    InitializePhysicsStorage(self, collection, carried_5c, nullptr);
    InitializePhysicsObservers(self, override_8c);

    // 0x006885D3..0x00688600.
    {
        const unsigned name_hash = ::nfs::Named<HashFn>(&::nfs::HashString)(TaskName());
        void* const task = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&name_hash, 1.0f, nullptr, nullptr);
        At<void*>(self, 0x7c) = task;
    }

    // 0x00688605.
    ::nfs::CodeAt<PublishFn>(0x006fbed0u)(At<void*>(self, 0x34));
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00686790, nfs::car::PhysicsObject::InitializeFromNames);
NFS_DIAGNOSTIC_CODE(0x00686790, nfs::car::PhysicsObject::InitializeFromNames);
NFS_BIND_CODE(0x006883e0, nfs::car::PhysicsObject::InitializeFromRecord);
NFS_DIAGNOSTIC_CODE(0x006883e0, nfs::car::PhysicsObject::InitializeFromRecord);
