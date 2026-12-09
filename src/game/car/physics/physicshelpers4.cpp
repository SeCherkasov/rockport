#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/vehicle_registries.h"
#include "game/containers/pair_sequence.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/containers/sorted_pair_lookup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/car/physics/smackable_physics_object.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"
#include "game/sim/object_index_lifetime.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);;
using Notify_728920Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::world


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep01 {
void* NFS_THISCALL LookupInLists_681340(void* self, unsigned key);
}  // namespace nfs::sweep01
namespace nfs::world {
}  // namespace nfs::world



// Advance, AnyActive, Apply, Check and others, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0067C290, 35 bytes. With bit 0 of +0x10 set, 0x0067C220 (cdecl, two
// words: the object and the index) runs for indices 0 to 6. cdecl, `ret`.
using Apply67c290EachFn = void(void* object, int index);

void Apply_67c290(void* object) {
    if ((At<unsigned char>(object, 0x10) & 0x1) == 0) {
        return;
    }
    for (int index = 0; index < 7; ++index) {
        ::nfs::CodeAt<Apply67c290EachFn>(0x0067c220u)(object, index);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067E3F0, 58 bytes. Heapify of 24-byte elements: with more than one
// element in [first, last) (`imul 0x2AAAAAAB; sar 2`), calls make_heap
// 0x0067B110 (cdecl, `add esp,0x14`) with (first, last, pred, 0, 0).
// Cdecl, bare `ret`.
using Heap67e3f0Fn = void(void* first, void* last, void* pred, int a,
                          int b);

void Heapify_67e3f0(unsigned char* first, unsigned char* last, void* pred) {
    if ((last - first) / 24 > 1) {
        ::nfs::CodeAt<Heap67e3f0Fn>(0x0067b110u)(first, last, pred, 0, 0);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067E7C0, 59 bytes. Heap pop over 4-byte elements: with more than one
// element (the byte span rounded down to words, signed), the last word is
// taken, the first moved into its place, and the heap re-adjusted from
// hole 0 over the rest with the taken word (0x00676CE0, cdecl, five
// words, the predicate last). Cdecl, `ret`.
using PopHeap67e7c0AdjustFn = void(unsigned* first, int hole, int count,
                                   unsigned value, unsigned predicate);

void PopHeap_67e7c0(unsigned* first, unsigned* last, unsigned predicate) {
    const int bytes = static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                                       reinterpret_cast<unsigned char*>(first));
    if ((bytes & ~3) <= 4) {
        return;
    }
    const unsigned value = last[-1];
    last[-1] = *first;
    CodeAt<PopHeap67e7c0AdjustFn>(0x00676ce0u)(first, 0, (bytes - 4) >> 2,
                                               value, predicate);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067E9B0, 64 bytes. Destructor body: the vtable becomes 0x008AA150,
// the ten slots 0..9 are released from the registry at 0x0092CD18
// (0x0067AD40, thiscall, `ret 0x8`: this -- or null when this + 8 is
// null, tested on every pass -- and the slot), the vtable becomes
// 0x00890970 and this is removed from the list at +0x4
// (UTL::COM::Object::_IList::Remove 0x005D5A50, thiscall, `ret 0x4`).
// Thiscall, bare `ret`.
using Destroy67e9b0RemoveFn = void NFS_THISCALL(void* list, void* object);

void NFS_THISCALL Destroy_67e9b0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    auto& policy = *reinterpret_cast<volatile unsigned*>(self);
    policy = NFS_AT(vehicleIndexRegistrationDispatch);
    const unsigned face = reinterpret_cast<unsigned>(self) + 8u;
    for (unsigned slot = 0u; slot < 10u; ++slot) {
        sim::SimulationObjectIndexSlots::RemoveFace(reinterpret_cast<void*>(face), slot);
    }
    void* const list = *reinterpret_cast<void* const volatile*>(at + 4u);
    policy = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Destroy67e9b0RemoveFn>(0x005d5a50u)(list, self);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067F510, 76 bytes. Erases the first node of the list at +0x4 whose
// word +0x8 equals the key (find 0x0067DD40, cdecl, four words, answers
// its first): the node is unlinked, returned to gFastMem (0x005D0370,
// thiscall, `ret 0xc`, 12 bytes) and the count at +0x8 drops.
// thiscall, `ret 0x4`.
using Remove67f510FindFn = void** (void** out, void* first, void* last,
                                   const unsigned* key);

void NFS_THISCALL Remove_67f510(void* self, unsigned key) {
    void* const head = At<void*>(self, 0x4);
    void* found;
    void* const node = *CodeAt<Remove67f510FindFn>(0x0067dd40u)(
        &found, *static_cast<void**>(head), head, &key);
    if (node == At<void*>(self, 0x4)) {
        return;
    }
    At<void*>(At<void*>(node, 0x4), 0x0) = At<void*>(node, 0x0);
    At<void*>(At<void*>(node, 0x0), 0x4) = At<void*>(node, 0x4);
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, node, 0xc, nullptr);
    --At<int>(self, 0x8);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067F560, 75 bytes. Finds the key (a copy of the word the argument
// points at) in the tree at +0x90 (0x0067D270, thiscall, `ret 0x8`, the
// iterator written through its first word); answers false at the end
// (+0x94) or with no value at node +0x10, else whether the value's byte
// +0x2D is clear. thiscall, `ret 0x4`.
using Check67f560FindFn = void NFS_THISCALL(void* self, void** out,
                                            const unsigned* key);

bool NFS_THISCALL Check_67f560(void* self, const unsigned* key) {
    const unsigned copy = *key;
    void* found;
    CodeAt<Check67f560FindFn>(0x0067d270u)(
        static_cast<unsigned char*>(self) + 0x90, &found, &copy);
    if (found == At<void*>(self, 0x94)) {
        return false;
    }
    void* const value = At<void*>(found, 0x10);
    if (value == nullptr) {
        return false;
    }
    return At<unsigned char>(value, 0x2d) == 0;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0067F5B0, 51 bytes. Whether the key *argument is in the map at +0x90:
// the key is copied into the argument's own slot, 0x0067D270 (thiscall,
// `ret 0x8`, result iterator first, key second) finds it, and the answer
// is the found node differing from the head at +0x94. thiscall,
// `ret 0x4`, byte answer.
using Has67f5b0FindFn = void** NFS_THISCALL(void* self, void** result,
                                            const unsigned* key);

bool NFS_THISCALL Contains_67f5b0(void* self, const unsigned* source) {
    const unsigned key = *source;
    void* found;
    void** const at = CodeAt<Has67f5b0FindFn>(0x0067d270u)(
        &At<unsigned char>(self, 0x90), &found, &key);
    return *at != At<void*>(self, 0x94);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0067BE90, 234 bytes. Destructor body: restores the eight vtable words
// the constructor 0x0067BC20 wrote; when the resource holder at +0xF0 is
// set its +0x38 is cleared and, unless byte +0xEC is already 1, the
// resource found for holder +0x2C (0x00723C90, cdecl) loses flag 0x10 in
// byte +0x04 and is retired (0x00728920, thiscall), and +0xEC becomes 1.
// Then the live counter 0x0092617C drops, the list node at +0xE4 gets vtable
// 0x00890970 and is removed from its list (0x005D5A50, `ret 0x4`), and the
// base destructor 0x0067B970 runs. Thiscall, bare `ret`.
using Find67be90Fn = void*(void* key);
using Plain67be90Fn = unsigned NFS_THISCALL (void* self);

// 0x00681540, 222 bytes. Factory for the object 0x0067BC20 builds: refused
// (null) once the live counter 0x0092617C reaches 0x800; the geometry for
// owner +0x24 comes from the table at 0x0092C5B8 (0x00681340, `ret 0x4`, key
// by value) and must have a count at +0x04 of at least 1 (signed); with the
// collection set, the half dimensions of its bounds at +0x10 (0x00668520,
// `ret 0x4`) must have a squared length (0x00401A20, wide answer) that is
// not <= 0 -- `test ah,0x41; jnp` on 0x006815C6 leaves unordered on the
// building side. 0xF4 bytes from gFastMem (0x005D29D0, `ret 0x8`) are then
// constructed by 0x0067BC20 (`ret 0x10`) with (owner, bounds, collection,
// extra). Cdecl, bare `ret`.
using Lookup681540Fn = void* NFS_THISCALL(void* table, unsigned key);
using Half681540Fn = void NFS_THISCALL(void* bounds, float* out);
using LengthSquare681540Fn = long double(const float* vector);
using Build681540Fn = void* NFS_THISCALL(void* self, void* owner,
                                         void* bounds, void* collection,
                                         void* extra);

void* Create_681540(void* owner, void* collection, void* extra) {
    if (NFS_OBJ(bss_0092617C) >= 0x800u) {
        return nullptr;
    }
    unsigned char* const geometry = static_cast<unsigned char*>(
        ::nfs::Named<Lookup681540Fn>(&::nfs::sweep01::LookupInLists_681340)(
            reinterpret_cast<void*>(NFS_AT(bss_0092C5B8)),
            At<unsigned>(owner, 0x24)));
    if (geometry == nullptr || At<int>(geometry, 4) < 1) {
        return nullptr;
    }
    unsigned char* const bounds = geometry + 0x10;
    if (bounds == nullptr || collection == nullptr) {
        return nullptr;
    }
    float half[3];
    ::nfs::CodeAt<Half681540Fn>(0x00668520u)(bounds, half);
    const long double length =
        ::nfs::CodeAt<LengthSquare681540Fn>(0x00401a20u)(half);
    if (length <= static_cast<long double>(NFS_OBJ(sharedFloatZero))) {
        return nullptr;
    }
    void* const object = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0xf4u, nullptr);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::CodeAt<Build681540Fn>(0x0067bc20u)(object, owner, bounds,
                                                     collection, extra);
}

// 0x00681620, 123 bytes. Refreshes the attached object at +0x38: unless
// +0x34 has any of the mask bits, the resource for +0x2C (0x00723C90) loses
// flag 0x10 and is retired (0x00728920), and the collection for key +0x28
// in the class held at 0x00926180 (Attrib::Class::GetCollection 0x00455960,
// `ret 0x4`) feeds 0x00681540 (cdecl) with this and the second argument --
// or +0x38 is cleared when there is none. Whenever +0x38 ends up null the
// resource gets flag 0x10 back and is retired again. Thiscall, `ret 0x8`.
using Collection681620Fn = void* NFS_THISCALL(void* klass, unsigned key);

void NFS_THISCALL Refresh_681620(void* self, unsigned mask, void* extra) {
    if ((At<unsigned>(self, 0x34) & mask) == 0) {
        void* const resource = ::nfs::CodeAt<Find67be90Fn>(0x00723c90u)(
            At<void*>(self, 0x2c));
        if (resource != nullptr) {
            At<unsigned char>(resource, 4) &= 0xef;
            ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(resource);
        }
        void* const collection =
            ::nfs::CodeAt<Collection681620Fn>(0x00455960u)(
                NFS_OBJ(bss_00926180), At<unsigned>(self, 0x28));
        if (collection != nullptr) {
            At<void*>(self, 0x38) =
                ::nfs::Named<decltype(Create_681540)>(&::nfs::car::Create_681540)(
                    self, collection, extra);
        } else {
            At<void*>(self, 0x38) = nullptr;
        }
    }
    if (At<void*>(self, 0x38) == nullptr) {
        void* const resource = ::nfs::CodeAt<Find67be90Fn>(0x00723c90u)(
            At<void*>(self, 0x2c));
        if (resource != nullptr) {
            At<unsigned char>(resource, 4) |= 0x10;
            ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(resource);
        }
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00682840, 50 bytes. Sort entry: calls 0x00681020 (cdecl, four words)
// with first, last, the signed element count (last - first) / 24 (the
// 0x2AAAAAAB multiply with `sar 2`) and the third argument. cdecl, bare
// `ret`.
using Sort682840Fn = void(void* first, void* last, int count,
                          void* predicate);

void Sort_682840(void* first, void* last, void* predicate) {
    const int bytes =
        static_cast<int>(static_cast<unsigned char*>(last) -
                         static_cast<unsigned char*>(first));
    ::nfs::CodeAt<Sort682840Fn>(0x00681020u)(first, last, bytes / 24, predicate);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00683500, 66 bytes. Removes a key from the map at +0xBC: it is
// looked up (0x0067D350, thiscall, `ret 0x8`: iterator out, pointer to
// the key), and a node other than the head at +0xC0 is erased
// (0x00682AB0, thiscall, `ret 0x8`: iterator out, node; the original
// lets the answer land in the key's own stack slot) and byte +0xC8 set.
// Thiscall, `ret 0x4` (vtable 0x008AA828 slot 5).
using Remove683500FindFn = void NFS_THISCALL(void* map, void** node,
                                             const unsigned* key);
using Remove683500EraseFn = void NFS_THISCALL(void* map, void** next,
                                              void* node);

void NFS_THISCALL Remove_683500(void* self, unsigned key) {
    unsigned char* const map = static_cast<unsigned char*>(self) + 0xbc;
    void* node;
    ::nfs::CodeAt<Remove683500FindFn>(0x0067d350u)(map, &node, &key);
    if (node == At<void*>(self, 0xc0)) {
        return;
    }
    void* next;
    ::nfs::CodeAt<Remove683500EraseFn>(0x00682ab0u)(map, &next, node);
    At<unsigned char>(self, 0xc8) = 1u;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00683E50, 74 bytes. Inserts the pair {*argument, argument} into the
// sorted vector of 8-byte pairs at +0x4..+0x8: the place is its lower
// bound by the first word (0x0067DDC0, cdecl, five words, the iterator
// written through its first; an empty predicate as the fifth), the insert
// one copy there (0x00681E20, thiscall, `ret 0xc`). thiscall, `ret 0x4`.
struct Pair683e50 {
    unsigned key;
    const unsigned* owner;
};


void NFS_THISCALL Insert_683e50(void* self, const unsigned* owner) {
    Pair683e50 pair;
    pair.key = *owner;
    pair.owner = owner;
    void* where;
    ::nfs::containers::SortedPairLookup::UpperBoundTo(
        &where, At<void*>(self, 0x4), At<void*>(self, 0x8), &pair);
    ::nfs::containers::PairSequence::InsertPooled(reinterpret_cast<::nfs::containers::PairSequenceState*>(self), where, 1u, &pair);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00684B60, 74 bytes. The value the tree at +0x90 maps the key (a copy
// of the word the argument points at) to: absent keys (find 0x0067D200,
// thiscall, `ret 0x8`, meeting the end +0x94) give 0, present ones the
// word operator[] (0x00684710, thiscall, `ret 0x4`) answers the address
// of. thiscall, `ret 0x4`.
using Lookup684b60FindFn = void** NFS_THISCALL(void* self, void** out,
                                               const unsigned* key);
using Lookup684b60IndexFn = unsigned* NFS_THISCALL(void* self,
                                                   const unsigned* key);

unsigned NFS_THISCALL Lookup_684b60(void* self, const unsigned* key) {
    const unsigned copy = *key;
    void* const tree = static_cast<unsigned char*>(self) + 0x90;
    void* found;
    if (*CodeAt<Lookup684b60FindFn>(0x0067d200u)(tree, &found, &copy) ==
        At<void*>(self, 0x94)) {
        return 0;
    }
    return *CodeAt<Lookup684b60IndexFn>(0x00684710u)(tree, &copy);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

// 0x00684DB0, 59 bytes. Whether any object in the pointer array at
// [0x009357BC] ([0x009357C4] entries, both re-read each step) answers
// true to 0x00684C60 (thiscall). Cdecl, `ret`.
using Any684db0TestFn = bool NFS_THISCALL(void* self);

bool AnyActive_684db0() {
    for (void** entry = Global<void**>(NFS_AT(vehicleBroadphaseRegistry, offsetof(::nfs::array::Array, data)));
         entry != Global<void**>(NFS_AT(vehicleBroadphaseRegistry, offsetof(::nfs::array::Array, data))) + static_cast<unsigned>(NFS_OBJ(vehicleBroadphaseRegistry, .owners.descriptor.count));
         ++entry) {
        if (::nfs::CodeAt<Any684db0TestFn>(0x00684c60u)(*entry)) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067c290, nfs::car::Apply_67c290);
NFS_DIAGNOSTIC_CODE(0x0067c290, nfs::car::Apply_67c290);
NFS_BIND_CODE(0x0067e3f0, nfs::car::Heapify_67e3f0);
NFS_DIAGNOSTIC_CODE(0x0067e3f0, nfs::car::Heapify_67e3f0);
NFS_BIND_CODE(0x0067e7c0, nfs::car::PopHeap_67e7c0);
NFS_DIAGNOSTIC_CODE(0x0067e7c0, nfs::car::PopHeap_67e7c0);
NFS_BIND_CODE(0x0067e9b0, nfs::car::Destroy_67e9b0);
NFS_DIAGNOSTIC_CODE(0x0067e9b0, nfs::car::Destroy_67e9b0);
NFS_BIND_CODE(0x0067f510, nfs::car::Remove_67f510);
NFS_DIAGNOSTIC_CODE(0x0067f510, nfs::car::Remove_67f510);
NFS_BIND_CODE(0x0067f560, nfs::car::Check_67f560);
NFS_DIAGNOSTIC_CODE(0x0067f560, nfs::car::Check_67f560);
NFS_BIND_CODE(0x0067f5b0, nfs::car::Contains_67f5b0);
NFS_DIAGNOSTIC_CODE(0x0067f5b0, nfs::car::Contains_67f5b0);
NFS_BIND_CODE(0x00681540, nfs::car::Create_681540);
NFS_DIAGNOSTIC_CODE(0x00681540, nfs::car::Create_681540);
NFS_BIND_CODE(0x00681620, nfs::car::Refresh_681620);
NFS_DIAGNOSTIC_CODE(0x00681620, nfs::car::Refresh_681620);
NFS_BIND_CODE(0x00682840, nfs::car::Sort_682840);
NFS_DIAGNOSTIC_CODE(0x00682840, nfs::car::Sort_682840);
NFS_BIND_CODE(0x00683500, nfs::car::Remove_683500);
NFS_DIAGNOSTIC_CODE(0x00683500, nfs::car::Remove_683500);
NFS_BIND_CODE(0x00683e50, nfs::car::Insert_683e50);
NFS_DIAGNOSTIC_CODE(0x00683e50, nfs::car::Insert_683e50);
NFS_BIND_CODE(0x00684b60, nfs::car::Lookup_684b60);
NFS_DIAGNOSTIC_CODE(0x00684b60, nfs::car::Lookup_684b60);
NFS_BIND_CODE(0x00684db0, nfs::car::AnyActive_684db0);
NFS_DIAGNOSTIC_CODE(0x00684db0, nfs::car::AnyActive_684db0);

NFS_BIND_CODE(0x0067ea20,
    nfs::memory::DeleteOwnedStorage<0x0067ea20, &nfs::car::Destroy_67e9b0>);
NFS_DIAGNOSTIC_CODE(0x0067ea20,
    nfs::memory::DeleteOwnedStorage<0x0067ea20, &nfs::car::Destroy_67e9b0>);
