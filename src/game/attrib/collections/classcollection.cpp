#include "game/attrib/database/database.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// The environment effects collection named by the key at record offset +0x08.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006E9D90, 22 bytes. Attrib::FindCollectionWithDefault (0x00456050,
// cdecl: class key, collection key; answers the collection) for the class
// 0xEBCEE74C and the key at record + 8. cdecl, one word, `ret`.

void* FindCollection_6e9d90(void* record) {
    return Database::FindCollectionOrDefault(0xebcee74cu, At<unsigned>(record, 0x8));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006e9d90, nfs::attrib::FindCollection_6e9d90);
NFS_DIAGNOSTIC_CODE(0x006e9d90, nfs::attrib::FindCollection_6e9d90);
