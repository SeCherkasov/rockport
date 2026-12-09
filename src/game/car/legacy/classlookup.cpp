#include "game/attrib/database/current_database.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL DatabaseFindClass(void* database, unsigned class_key);
}  // namespace nfs::attrib



// The attribute class with key 0xCE70D7DB, found once at start-up and kept
// at 0x00926180, and lookups of collections in it.

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0066B670, 17 bytes. The collection `key` of the class held at
// 0x00926180 (Attrib::Class::GetCollection, 0x00455960, thiscall, ret 4).
// Called by 0x00677540 and 0x006B0500. cdecl, `ret`.
using Get66b670Fn = void* NFS_THISCALL(void* cls, unsigned key);

void* GetCollection_66b670(unsigned key) {
    return ::nfs::CodeAt<Get66b670Fn>(0x00455960u)(NFS_OBJ(bss_00926180), key);
}

// 0x0066B690, 22 bytes. Finds class 0xCE70D7DB in the database held at
// 0x0090DCBC (0x00455BC0, thiscall, ret 4) and keeps it at 0x00926180.
// Called by InitializeEverything (0x00665FC0). cdecl, `ret`.
using Find66b690Fn = void* NFS_THISCALL(void* database, unsigned key);

void FindClass_66b690() {
    NFS_OBJ(bss_00926180) = ::nfs::Named<Find66b690Fn>(&::nfs::attrib::DatabaseFindClass)(
        ::nfs::attrib::CurrentDatabase(), 0xce70d7dbu);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b670, nfs::car::GetCollection_66b670);
NFS_DIAGNOSTIC_CODE(0x0066b670, nfs::car::GetCollection_66b670);
NFS_BIND_CODE(0x0066b690, nfs::car::FindClass_66b690);
NFS_DIAGNOSTIC_CODE(0x0066b690, nfs::car::FindClass_66b690);
