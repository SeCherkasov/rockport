#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/dead/legacy/class_0089d348.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0058EEC0, 139 bytes. Constructor: the table 0x89D348, an empty ring
// at +0xC (both links to itself), then a 0x10-byte node from 0x652ad0
// (table 0x89C2BC, the argument at +0xC) linked at the tail by its word
// +0x4 -- a failed allocation links null, as the original does. Words
// +0x14..+0x24 cleared, byte +0x28 set. Answers self.
// Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Construct_58eec0(void* self, unsigned argument) {
    auto* const obj = static_cast<Class_0089D348*>(self);
    obj->field_0 = NFS_AT(rdata_0089D344, 0x4);
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0xc;
    At<void*>(ring, 0x0) = ring;
    ::nfs::StoreWord<void*>(ring, 0x4, ring);
    unsigned char* const block =
        static_cast<unsigned char*>(::nfs::memory::runtime::Allocate(0x10));
    unsigned char* node = nullptr;
    if (block != nullptr) {
        At<unsigned>(block, 0x0) = NFS_AT(rdata_0089C2BC);
        At<unsigned>(block, 0xc) = argument;
        node = block + 0x4;
    }
    node = ::nfs::Opaque(node);
    unsigned char* const last = At<unsigned char*>(ring, 0x4);
    At<void*>(last, 0x0) = node;
    At<void*>(ring, 0x4) = node;
    At<void*>(node, 0x0) = ring;
    At<void*>(node, 0x4) = last;
    obj->field_14 = 0;
    obj->field_24 = 0;
    obj->field_20 = 0;
    obj->field_1c = 0;
    obj->field_18 = 0;
    obj->field_28 = 1;
    return self;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x0058eec0, nfs::dead::Construct_58eec0);
NFS_DIAGNOSTIC_CODE(0x0058eec0, nfs::dead::Construct_58eec0);
