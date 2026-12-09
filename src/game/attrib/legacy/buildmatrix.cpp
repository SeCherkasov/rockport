#include "game/attrib/database/database.h"
#include "game/memory/runtime_memory.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);;
using HandleReleaseFn = void NFS_THISCALL(CollectionHandle* self);;
void NFS_THISCALL CursorRelease(EntryCursor* self);;
using CursorReleaseFn = void NFS_THISCALL(EntryCursor* self);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL UnloadVault_5ee0f0(void* self);
}  // namespace nfs::attrib
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::race {
}  // namespace nfs::race



namespace nfs::attrib {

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

// 0x005DB620, 137 bytes. Builds a placement matrix into `out`: identity,
// turned by the attribute 0x5A6A57C6 of the instance at +0x4 (index 0,
// DefaultDataArea(4) when missing) times 0x008A3874, rounded to float
// (fstp at 0x5DB685) and applied by 0x5C6BB0 in place; the translation row
// is copied from +0x28..+0x30. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL BuildMatrix_5db620(void* self, void* out) {
    using TurnFn = void(void* source, float turns, void* result);
    unsigned* const matrix = static_cast<unsigned*>(out);
    matrix[0x0] = 0x3f800000u;
    matrix[0x5] = 0x3f800000u;
    matrix[0xa] = 0x3f800000u;
    matrix[0xf] = 0x3f800000u;
    matrix[0xe] = 0;
    matrix[0xd] = 0;
    matrix[0xc] = 0;
    matrix[0xb] = 0;
    matrix[0x9] = 0;
    matrix[0x8] = 0;
    matrix[0x7] = 0;
    matrix[0x6] = 0;
    matrix[0x4] = 0;
    matrix[0x3] = 0;
    matrix[0x2] = 0;
    matrix[0x1] = 0;
    const auto* handle = reinterpret_cast<const CollectionHandle*>(
        static_cast<unsigned char*>(self) + 0x4);
    const auto* value = static_cast<const float*>(handle->ValuePointer(0x5a6a57c6u, 0));
    if (value == nullptr) {
        value = static_cast<const float*>(DefaultValuePtr(4));
    }
    volatile float turns = *value * NFS_OBJ(rdata_008A3874);
    ::nfs::CodeAt<TurnFn>(0x005c6bb0u)(out, turns, out);
    matrix[0xc] = At<unsigned>(self, 0x28);
    matrix[0xd] = At<unsigned>(self, 0x2c);
    matrix[0xe] = At<unsigned>(self, 0x30);
}

// 0x005E28B0, 183 bytes. GRuntimeInstance::IsDerivedFromTemplate: walks the
// parent keys of the instance at +0x4 (0x4546A0) through the gameplay
// class 0x5CEA9D46 (FindCollection 0x455FD0, a local handle 0x452380 with
// DefaultDataArea(8) for a missing base, released by 0x45A430), answering
// true on the first parent equal to `key`. Thiscall, one stack word,
// `ret 0x4`.
bool NFS_THISCALL IsDerivedFrom_5e28b0(void* self, unsigned key) {
    const auto* handle = reinterpret_cast<const CollectionHandle*>(
        static_cast<unsigned char*>(self) + 0x4);
    unsigned parent = handle->ParentKey();
    while (parent != 0) {
        if (parent == key) {
            return true;
        }
        ::nfs::attrib::CollectionHandle level;
        level.Initialize(Database::FindCollection(0x5cea9d46u, parent), 0, nullptr);
        if (level.base == 0) {
            level.base = reinterpret_cast<unsigned>(
                DefaultValuePtr(8));
        }
        parent = level.ParentKey();
        level.Release();
    }
    return false;
}


// 0x005E9BE0, 138 bytes. Constructor: opens the handle over `collection`
// (0x5E2580), clears +0x14 and +0x18, and when the attribute 0x93FD9FDA
// (0x454810, the default area 0x6269B0 when missing) holds a word, keeps
// the table the registry at [0x91E00C] finds for it (0x5E3E60) at +0x14
// with its flag 0x2 set. The EH frame only unwinds the handle. Thiscall,
// one stack word, `ret 0x4`; answers the object.


// 0x005F1830, 104 bytes. Releases the 0x40-byte vault requests at +0x24
// (count +0x20): each one in use (first word) is unloaded (0x5EE0F0), the
// count cleared and the array freed (Heap_Free); then the block at +0x28
// goes back through 0x652B10. Both pointers end zero. Thiscall, bare `ret`.
void NFS_THISCALL Release_5f1830(void* self) {
    using UnloadFn = void NFS_THISCALL(void* request);
    using HeapFreeFn = void(void* block);
    if (At<void*>(self, 0x24) != nullptr) {
        for (unsigned i = 0, offset = 0; i < At<unsigned>(self, 0x20);
             ++i, offset += 0x40) {
            unsigned char* const request =
                At<unsigned char*>(self, 0x24) + offset;
            if (At<unsigned>(request, 0x0) != 0) {
                ::nfs::Named<UnloadFn>(&::nfs::attrib::UnloadVault_5ee0f0)(request);
            }
        }
        void* const array = At<void*>(self, 0x24);
        At<unsigned>(self, 0x20) = 0;
        ::nfs::Named<HeapFreeFn>(&::nfs::memory::HeapFree)(array);
        At<void*>(self, 0x24) = nullptr;
    }
    if (At<void*>(self, 0x28) != nullptr) {
        ::nfs::memory::runtime::Release(At<void*>(self, 0x28));
        At<void*>(self, 0x28) = nullptr;
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005db620, nfs::attrib::BuildMatrix_5db620);
NFS_DIAGNOSTIC_CODE(0x005db620, nfs::attrib::BuildMatrix_5db620);
NFS_BIND_CODE(0x005e28b0, nfs::attrib::IsDerivedFrom_5e28b0);
NFS_DIAGNOSTIC_CODE(0x005e28b0, nfs::attrib::IsDerivedFrom_5e28b0);
NFS_BIND_CODE(0x005f1830, nfs::attrib::Release_5f1830);
NFS_DIAGNOSTIC_CODE(0x005f1830, nfs::attrib::Release_5f1830);
