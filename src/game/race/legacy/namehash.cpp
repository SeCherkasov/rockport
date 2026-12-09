#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// NameHash, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// The two blocks at +0xC and +0x10 of a race parameter set are brought up
// to date: a present block whose first word is zero is handed to the loader
// at 0x005FA780 (thiscall, `ret 0x4`) on the object at 0x0091E00C, read
// afresh for each block.
inline void MakeBlocksCurrent(void* self) {
    ::nfs::attrib::GameplayVault* const first = At<::nfs::attrib::GameplayVault*>(self, 0xc);
    if (first != nullptr && first->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            first);
    }
    ::nfs::attrib::GameplayVault* const second = At<::nfs::attrib::GameplayVault*>(self, 0x10);
    if (second != nullptr && second->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            second);
    }
}

}  // namespace

// 0x005FB490, 76 bytes. Brings both blocks up to date, then answers the
// string hash (bStringHash 0x00460BF0, cdecl) of the name 0x005FB420
// (thiscall, `ret 0x4`) gives for the argument. Thiscall, `ret 0x4`.
using Hash5fb490HashFn = unsigned(const char* text);

unsigned NFS_THISCALL NameHash_5fb490(void* self, unsigned which) {
    MakeBlocksCurrent(self);
    const char* const name =
        static_cast<const char*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(self)->BarrierName(static_cast<int>(which)));
    return ::nfs::Named<Hash5fb490HashFn>(&::nfs::str::Hash)(name);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005fb490, nfs::race::NameHash_5fb490);
NFS_DIAGNOSTIC_CODE(0x005fb490, nfs::race::NameHash_5fb490);
