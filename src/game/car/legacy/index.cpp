#include "game/sim/object.h"
#include "game/world/original_data/streaming_bounds_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
}  // namespace nfs::stl



// Create, Destroy, Drop, Handle and others, zPhysics.obj.

namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The value std::map<int, word> inserts: key and a zero word.
struct Pair684890 {
    int key;
    unsigned value;
};

}  // namespace

// 0x00684890, 121 bytes. std::map<int, word>::operator[]: lower bound from
// the root (head +0x04; nil flag at +0x15, key at +0x0C, left +0, right +8);
// when that is the head or the key is below the found one, {key, 0} is
// inserted at it as the hint (0x00683AD0, `ret 0xc`, answers through the
// hidden iterator). Answers the address of the value at node +0x10.
// Thiscall, `ret 0x4`.
using Insert684890Fn = unsigned char** NFS_THISCALL(void* self,
                                                    unsigned char** result,
                                                    unsigned char* hint,
                                                    Pair684890* value);

void* NFS_THISCALL Index_684890(void* self, const int* key) {
    unsigned char* found = At<unsigned char*>(self, 4);
    unsigned char* node = At<unsigned char*>(found, 4);
    while (At<unsigned char>(node, 0x15) == 0) {
        if (At<int>(node, 0xc) < *key) {
            node = At<unsigned char*>(node, 8);
        } else {
            found = node;
            node = At<unsigned char*>(node, 0);
        }
    }
    if (found == At<unsigned char*>(self, 4) || *key < At<int>(found, 0xc)) {
        Pair684890 value;
        value.key = *key;
        value.value = 0;
        unsigned char* inserted;
        found = *::nfs::CodeAt<Insert684890Fn>(0x00683ad0u)(self, &inserted,
                                                           found, &value);
    }
    return found + 0x10;
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0067B650, 158 bytes. Shutdown of a vehicle component, called with the
// sub-object at +0x2C of the Sim::Object: removes the task at +0xE0
// (Sim::Object::RemoveTask 0x006E9C90, `ret 0x4`) and clears it; releases
// +0xD8 through slot +0x60 unless byte +0xE5 is set, then clears it; calls
// slots +0x20 and +0x2C of +0xE8 (re-read between them); calls slot +0x04 of
// +0xEC with (0x308, 0); sets byte +0x1C; hands the object to the manager at
// 0x00934D90 through 0x00676540 (`ret 0x4`); closes the service at +0x5C
// (0x006EEA10, `ret 0x4`) and clears it. Thiscall, bare `ret`.
using Plain67be90Fn = void NFS_THISCALL(void* self);
// 0x006EE930 answers in eax; the named seats drop it.
using Remove67be90Fn = void NFS_THISCALL(void* list, void* node);

// 0x00687240, 138 bytes. Message handler for id 0x8003B900: a 0x1C-byte
// object from gFastMem (0x005D29D0) is built from the message (0x006870E0,
// `ret 0x4`, answers this) and pushed on the front of the ring whose head
// sits at 0x0092C5B8 (next at +0, prev at +4) -- written through even when
// the allocation failed, as the original does. Answers 1, or 0 for any other
// id. Cdecl, bare `ret`.
using Build687240Fn = void* NFS_THISCALL(void* self, void* message);

int Handle_687240(unsigned* message) {
    if (*message != 0x8003b900u) {
        return 0;
    }
    void* object = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x1cu, nullptr);
    if (object != nullptr) {
        object = ::nfs::CodeAt<Build687240Fn>(0x006870e0u)(object, message);
    }
    unsigned char* const old = static_cast<unsigned char*>(NFS_OBJ(streamingBoundsRegistry, .next));
    NFS_OBJ(streamingBoundsRegistry, .next) = object;
    At<void*>(old, 4) = object;
    At<void*>(object, 0) = old;
    At<unsigned>(object, 4) = NFS_AT(streamingBoundsRegistry);
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00684890, nfs::car::Index_684890);
NFS_DIAGNOSTIC_CODE(0x00684890, nfs::car::Index_684890);
NFS_BIND_CODE(0x00687240, nfs::car::Handle_687240);
NFS_DIAGNOSTIC_CODE(0x00687240, nfs::car::Handle_687240);
