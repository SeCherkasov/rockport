#include "game/attrib/collections/array.h"
#include "game/attrib/collections/collection.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void NFS_THISCALL CollectionReleaseValues(Collection* collection) {
    collection->ReleaseValues();
}

// Preserve the original full EAX word; callers may discard it. Flags and
// callback register residue are not a declared interface of this entry.
unsigned NFS_THISCALL WriteArrayElement_457b70(void* array, unsigned index,
                                             const void* source) {
    return static_cast<Array*>(array)->CopyElement(index, source);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00458280, nfs::attrib::CollectionReleaseValues);
NFS_DIAGNOSTIC_CODE(0x00458280, nfs::attrib::CollectionReleaseValues);
NFS_BIND_CODE(0x00457b70, nfs::attrib::WriteArrayElement_457b70);
NFS_DIAGNOSTIC_CODE(0x00457b70, nfs::attrib::WriteArrayElement_457b70);
