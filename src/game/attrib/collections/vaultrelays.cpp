#include "game/attrib/database/current_database.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL DatabaseFlush(void* self);
}  // namespace nfs::attrib


// Free functions and thin members that reach the attribute database, its
// vault slots and its arrays through a global.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x005C76B0, 19 bytes. The word at +0x00, with bit 0 of +0x04 set turned
// to (word & 0xFFFF2020) | 0x2020. Called by 0x005D0DF0
// (attrib/referencestep.cpp). thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Word_5c76b0(void* self) {
    unsigned word = At<unsigned>(self, 0x0);
    if ((At<unsigned char>(self, 0x4) & 1u) != 0) {
        word = (word & 0xffff2020u) | 0x2020u;
    }
    return word;
}

// 0x005FA860, 13 bytes. Hands this to the vault-slot object held at
// 0x0091E00C (0x005FA780, thiscall, ret 4). Called by 0x0062C2D0, which
// reads nothing back. thiscall, no stack words, `ret`.


void NFS_THISCALL Register_5fa860(void* self) {
    ::nfs::attrib::GameplayManager::Current()->LoadVault(
            reinterpret_cast<::nfs::attrib::GameplayVault*>(self));
}

// 0x0066B910, 11 bytes. Collects the garbage of the database held at
// 0x0090DCBC (0x0045C030, thiscall, no stack words). Called by 0x00590D40
// (attrib/slottables.cpp). cdecl, tail jump.
using Collect66b910Fn = void NFS_THISCALL(void* database);

void CollectGarbage_66b910() {
    ::nfs::Named<Collect66b910Fn>(&::nfs::attrib::DatabaseFlush)(::nfs::attrib::CurrentDatabase());
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c76b0, nfs::attrib::Word_5c76b0);
NFS_DIAGNOSTIC_CODE(0x005c76b0, nfs::attrib::Word_5c76b0);
NFS_BIND_CODE(0x005fa860, nfs::attrib::Register_5fa860);
NFS_DIAGNOSTIC_CODE(0x005fa860, nfs::attrib::Register_5fa860);
NFS_BIND_CODE(0x0066b910, nfs::attrib::CollectGarbage_66b910);
NFS_DIAGNOSTIC_CODE(0x0066b910, nfs::attrib::CollectGarbage_66b910);
