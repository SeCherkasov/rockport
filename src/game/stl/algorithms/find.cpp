#include "game/memory/pools/fast_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0061CA30, thiscall, ret 0xc: inserts a value next to a hint and
// writes the resulting node into *out; answers out.
struct Pair61d420 {
    unsigned key;
    unsigned first;
    unsigned second;
};
using InsertHint61d420Fn = void** NFS_THISCALL(void* tree, void** out,
                                               void* hint,
                                               const Pair61d420* value);
// 0x005D0370, thiscall on gFastMem, ret 0xc: returns a pool block.
constexpr auto kFastMem61d6d0 = NFS_DATA_LOCATION(fastMemoryPool);

// A vector as MSVC 7.1 lays it out: allocator word, begin, end, capacity.
struct Vector61fb40 {
    unsigned allocator;
    void** begin;
    void** end;
    void** capacity;
};
struct Pair61fb40 {
    unsigned key;
    Vector61fb40 value;
};
// 0x00619FB0, thiscall, ret 0x4: copy-constructs a vector.
using CopyVector61fb40Fn = void* NFS_THISCALL(Vector61fb40* self,
                                              const Vector61fb40* source);
// 0x0061F9D0, thiscall, ret 0xc: inserts next to a hint into *out.
using InsertHint61fb40Fn = void** NFS_THISCALL(void* tree, void** out,
                                               void* hint,
                                               const Pair61fb40* value);

}  // namespace

// 0x0061D420, 123 bytes. Map lookup by an unsigned key that inserts a
// zeroed eight-byte value when the key is missing; answers the address of
// the value (node +0x10). Node: +0x00 left, +0x04 parent, +0x08 right,
// +0x0C key, +0x19 the head flag. Lower bound at 0x0061D440 (`jae` keeps
// the node when its key is not below), found when key >= node key at
// 0x0061D45F. thiscall, ret 0x4.
void* NFS_THISCALL Find_61d420(void* self, const unsigned* key) {
    void* bound = At<void*>(self, 0x4);
    void* node = At<void*>(bound, 0x4);
    while (At<unsigned char>(node, 0x19) == 0) {
        if (At<unsigned>(node, 0xc) < *key) {
            node = At<void*>(node, 0x8);
        } else {
            bound = node;
            node = At<void*>(node, 0x0);
        }
    }
    if (bound != At<void*>(self, 0x4) && *key >= At<unsigned>(bound, 0xc)) {
        return static_cast<unsigned char*>(bound) + 0x10;
    }
    Pair61d420 value;
    value.key = *key;
    value.first = 0;
    value.second = 0;
    void* where;
    void** result = ::nfs::CodeAt<InsertHint61d420Fn>(0x0061ca30u)(
        self, &where, bound, &value);
    return static_cast<unsigned char*>(*result) + 0x10;
}

// 0x0061FB40, 208 bytes. map<unsigned, vector>::operator[]: finds the
// node for *key (flag +0x21, key +0x0C, lower bound at 0x0061FB74 keeps a
// node whose key is not below) and, when missing, inserts {key, copy of
// an empty vector} through 0x0061F9D0 and frees the copy's buffer to
// gFastMem. Answers the value (node +0x10). The SEH frame is the
// temporaries' cleanup and is not reproduced. thiscall, ret 0x4.
void* NFS_THISCALL Find_61fb40(void* self, const unsigned* key) {
    void* bound = At<void*>(self, 0x4);
    void* node = At<void*>(bound, 0x4);
    while (At<unsigned char>(node, 0x21) == 0) {
        if (At<unsigned>(node, 0xc) < *key) {
            node = At<void*>(node, 0x8);
        } else {
            bound = node;
            node = At<void*>(node, 0x0);
        }
    }
    if (bound == At<void*>(self, 0x4) || *key < At<unsigned>(bound, 0xc)) {
        Vector61fb40 empty;
        empty.begin = nullptr;
        empty.end = nullptr;
        empty.capacity = nullptr;
        Pair61fb40 value;
        value.key = *key;
        ::nfs::CodeAt<CopyVector61fb40Fn>(0x00619fb0u)(&value.value,
                                                       &empty);
        void* where;
        bound = *::nfs::CodeAt<InsertHint61fb40Fn>(0x0061f9d0u)(
            self, &where, bound, &value);
        void** buffer = value.value.begin;
        if (buffer != nullptr) {
            const int words = (reinterpret_cast<int>(value.value.capacity) -
                               reinterpret_cast<int>(buffer)) >> 2;
            ::nfs::memory::FastMemFree(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem61d6d0)), buffer,
                static_cast<unsigned>(words) * 4, nullptr);
        }
    }
    return static_cast<unsigned char*>(bound) + 0x10;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0061d420, nfs::stl::Find_61d420);
NFS_DIAGNOSTIC_CODE(0x0061d420, nfs::stl::Find_61d420);
NFS_BIND_CODE(0x0061fb40, nfs::stl::Find_61fb40);
NFS_DIAGNOSTIC_CODE(0x0061fb40, nfs::stl::Find_61fb40);
