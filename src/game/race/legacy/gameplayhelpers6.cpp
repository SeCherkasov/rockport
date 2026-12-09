#include "game/memory/runtime_memory.h"
#include "game/containers/ordered_tree_navigation.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL UnloadVault_5ee0f0(void* self);
}  // namespace nfs::attrib
namespace nfs::stl {
}  // namespace nfs::stl



// Assign, Clear, Copy, Destroy and others, zGameplay.obj.

namespace nfs::race {
namespace {
using PlainFn = void NFS_THISCALL(void* self);

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::race

namespace nfs::race {
// 0x005EE0F0: thiscall, bare `ret`.
using Unload5ef610Fn = void NFS_THISCALL(void* self);
// 0x00652B00: operator delete, cdecl.
using Delete5ef610Fn = void* (void* block);

// 0x005EF610, 35 bytes. Scalar deleting destructor: runs 0x005EE0F0 when
// the first word is set and, with bit 0 of `flags`, deletes the object.
// Answers `self`. Thiscall, `ret 0x4`.
void* NFS_THISCALL Destroy_5ef610(void* self, unsigned char flags) {
    if (At<unsigned>(self, 0x0u) != 0u) {
        ::nfs::Named<Unload5ef610Fn>(&::nfs::attrib::UnloadVault_5ee0f0)(self);
    }
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {using FastMemFreeFn = void NFS_THISCALL(void* pool, void* block, unsigned size,
                                        unsigned flag);

// Recursive tree erase shared by 0x005F2530 (node 0x24 bytes, nil flag at
// +0x21, node destructor 0x005EE720) and 0x005F9B50 (0x20 bytes, +0x1D,
// 0x005F8960): the right subtree (+0x8) goes through the body's own
// address, the node is destroyed (thiscall, bare `ret`) and handed back to
// gFastMem (0x005D0370, thiscall, `ret 0xc`, flag 0) when set, and the walk
// continues with the left child (+0x0), read before the node goes.
using EraseTreeFn = void NFS_THISCALL(void* tree, void* node);

template <unsigned Self, unsigned Nil, unsigned Destroy, unsigned Size>
inline void EraseTree(void* tree, void* node) {
    void* current = node;
    while (At<unsigned char>(current, Nil) == 0) {
        ::nfs::CodeAt<EraseTreeFn>(Self)(tree, At<void*>(current, 0x8));
        void* const left = At<void*>(current, 0x0);
        ::nfs::CodeAt<PlainFn>(Destroy)(current);
        if (current != nullptr) {
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, current, Size, nullptr);
        }
        current = left;
    }
}

}  // namespace

// 0x005F2530, 72 bytes. Tree erase for 0x24-byte nodes (nil flag +0x21,
// node destructor 0x005EE720); see EraseTree. Thiscall, `ret 0x4`.
void NFS_THISCALL Erase_5f2530(void* tree, void* node) {
    EraseTree<0x005f2530u, 0x21u, 0x005ee720u, 0x24u>(tree, node);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005F2DE0: tree insert with hint, thiscall, `ret 0xc` (result, where,
// value*); answers result.
using Insert5f4690Fn = void** NFS_THISCALL(void* tree, void** result,
                                           void* where, const void* value);
// 0x005E6320: tree iterator increment, thiscall, bare `ret`.

// 0x005F4690, 46 bytes. insert_iterator assignment: inserts `value` into
// the tree stored at +0x0 before the iterator at +0x4, keeps the answer as
// the iterator and advances it. Answers self. Thiscall, `ret 0x4`.
void* NFS_THISCALL Assign_5f4690(void* self, const void* value) {
    void** const iterator = &At<void*>(self, 0x4u);
    void* inserted;
    void** const result = ::nfs::CodeAt<Insert5f4690Fn>(0x005f2de0u)(
        At<void*>(self, 0x0u), &inserted, *iterator, value);
    *iterator = *result;
    reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(iterator)->Next();
    return self;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005F46C0: std::copy into an insert_iterator, cdecl; the body reads
// five words (out, first, last, container, position). The caller below
// pushes a sixth, `out` again, which the callee never reads.
using Copy5f5b20Fn = void**(void** out, void* first, void* last,
                            void* container, void* position, void** again);

// 0x005F5B20, 43 bytes. Forwards to 0x005F46C0 with its five arguments
// plus `out` once more as a sixth word, and answers `out`. Cdecl, bare
// `ret`.
void** Copy_5f5b20(void** out, void* first, void* last, void* container,
                   void* position) {
    ::nfs::CodeAt<Copy5f5b20Fn>(0x005f46c0u)(out, first, last, container,
                                             position, out);
    return out;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00452430, Attrib::Instance::GetCollection: thiscall, bare `ret`.

}  // namespace

// Slot +0x44 of the object's table: thiscall, answers an Attrib instance.
using Instance5f65b0Fn = void* NFS_THISCALL(void* object);
// 0x005F5240, map operator[]: thiscall, `ret 0x4` (key*); answers the
// value slot.
using Index5f65b0Fn = void** NFS_THISCALL(void* map, unsigned* key);

// 0x005F65B0, 49 bytes. Files `object` in the map at +0x8C under the
// collection of the instance its slot +0x44 answers. Thiscall, `ret 0x4`.
void NFS_THISCALL Register_5f65b0(void* self, void* object) {
    void* const instance = Slot<Instance5f65b0Fn>(object, 0x44u)(object);
    unsigned key =
        ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
    void** const slot = ::nfs::CodeAt<Index5f65b0Fn>(0x005f5240u)(
        static_cast<unsigned char*>(self) + 0x8c, &key);
    *slot = object;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005DD930: thiscall on the manager, `ret 0x4` (collection); answers a
// record.
using Find5f96b0Fn = void* NFS_THISCALL(void* manager, unsigned collection);
// 0x005F93D0: thiscall, bare `ret`.


// 0x005F96B0, 46 bytes. For a non-null instance: finds the record of its
// collection through the manager stored at 0x0091E00C and starts it
// (0x005F93D0) unless its byte +0x3C is set. Stdcall, `ret 0x4` -- nothing
// arrives in ecx.
void NFS_STDCALL StartFor_5f96b0(void* instance) {
    if (instance == nullptr) {
        return;
    }
    void* const manager = ::nfs::attrib::GameplayManager::Current();
    const unsigned collection =
        ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
    void* const record =
        ::nfs::CodeAt<Find5f96b0Fn>(0x005dd930u)(manager, collection);
    if (At<unsigned char>(record, 0x3cu) == 0) {
        static_cast<::nfs::race::GameplayActivity*>(record)->Start();
    }
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005F9B50, 72 bytes. Tree erase for 0x20-byte nodes (nil flag +0x1D,
// node destructor 0x005F8960); see EraseTree. Thiscall, `ret 0x4`.
void NFS_THISCALL Erase_5f9b50(void* tree, void* node) {
    EraseTree<0x005f9b50u, 0x1du, 0x005f8960u, 0x20u>(tree, node);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005F8D50: cdecl (first, second).
using Resolve5f9f40Fn = unsigned(void* first, void* second);

// 0x005F9F40, 33 bytes. 1 when 0x005F8D50 on the words +0x4 of the object
// and of `other` answers 0x9F0F7E84, else 0 (`sub; neg; sbb; inc`).
// Thiscall, `ret 0x4`.
int NFS_THISCALL Matches_5f9f40(void* self, void* other) {
    const unsigned answer = ::nfs::CodeAt<Resolve5f9f40Fn>(0x005f8d50u)(
        At<void*>(self, 0x4u), At<void*>(other, 0x4u));
    return answer == 0x9f0f7e84u ? 1 : 0;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
using AngleFn_5faef0 = float(unsigned first, unsigned second);

}  // namespace

// 0x005FAEF0, 30 bytes. Reads a 12-byte triple through 0x005FAE00 (same
// ecx) and answers the angle of 0x005CB5D0 over words 0 and 2, passed as
// raw bits (0x005FAEFC..0x005FAF04). Thiscall, no stack words, `ret`;
// st(0) is the callee's.
float NFS_THISCALL Heading_5faef0(void* self) {
    unsigned triple[3];
    static_cast<RaceParameters*>(self)->ReadStartHeading(triple);
    return ::nfs::CodeAt<AngleFn_5faef0>(0x005cb5d0u)(triple[0], triple[2]);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ef610, nfs::race::Destroy_5ef610);
NFS_DIAGNOSTIC_CODE(0x005ef610, nfs::race::Destroy_5ef610);
NFS_BIND_CODE(0x005f2530, nfs::race::Erase_5f2530);
NFS_DIAGNOSTIC_CODE(0x005f2530, nfs::race::Erase_5f2530);
NFS_BIND_CODE(0x005f4690, nfs::race::Assign_5f4690);
NFS_DIAGNOSTIC_CODE(0x005f4690, nfs::race::Assign_5f4690);
NFS_BIND_CODE(0x005f5b20, nfs::race::Copy_5f5b20);
NFS_DIAGNOSTIC_CODE(0x005f5b20, nfs::race::Copy_5f5b20);
NFS_BIND_CODE(0x005f65b0, nfs::race::Register_5f65b0);
NFS_DIAGNOSTIC_CODE(0x005f65b0, nfs::race::Register_5f65b0);
NFS_BIND_CODE(0x005f96b0, nfs::race::StartFor_5f96b0);
NFS_DIAGNOSTIC_CODE(0x005f96b0, nfs::race::StartFor_5f96b0);
NFS_BIND_CODE(0x005f9b50, nfs::race::Erase_5f9b50);
NFS_DIAGNOSTIC_CODE(0x005f9b50, nfs::race::Erase_5f9b50);
NFS_BIND_CODE(0x005f9f40, nfs::race::Matches_5f9f40);
NFS_DIAGNOSTIC_CODE(0x005f9f40, nfs::race::Matches_5f9f40);
NFS_BIND_CODE(0x005faef0, nfs::race::Heading_5faef0);
NFS_DIAGNOSTIC_CODE(0x005faef0, nfs::race::Heading_5faef0);
