#include "game/frontend/garage/state_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
void* NFS_THISCALL FindOrInsert_7aec00(void* self, unsigned key);
}  // namespace nfs::sweep13



// A flag of the entry kept in the table at 0x009B9EC0.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x007AEC00 (frontend/findorinsert.cpp): thiscall, one word, `ret 0x4`.
using Find7b01c0Fn = void* NFS_THISCALL(void* self, unsigned key);

}  // namespace

// 0x007B01C0, 39 bytes. 1 when the entry for the key in the table at
// 0x009B9EC0 (0x007AEC00) has its byte at +0x14 set, else 0. Stdcall, one
// word, `ret 0x4`.
int NFS_STDCALL IsFlagged_7b01c0(unsigned key) {
    void* const entry = ::nfs::Named<Find7b01c0Fn>(&::nfs::sweep13::FindOrInsert_7aec00)(
        reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), key);
    if (entry != nullptr && At<unsigned char>(entry, 0x14) != 0) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b01c0, nfs::frontend::IsFlagged_7b01c0);
NFS_DIAGNOSTIC_CODE(0x007b01c0, nfs::frontend::IsFlagged_7b01c0);
