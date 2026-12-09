#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

// The answer to a lookup that found nothing.
//
// This is the most-called function in the binary so far: 1182 call sites, all
// of the same shape — ask GetValuePtr for an attribute, and if it is not
// there, read the default instead.
//
//     if (void* p = GetValuePtr(owner, key, 0)) return p;
//     return DefaultValuePtr(sizeof(T));
//
// So the caller always gets a readable pointer and never has to check for
// null. What it reads through it is zero: an absent int is 0, an absent float
// is 0.0f, an absent vector is the origin.

namespace nfs::attrib {

void* DefaultValuePtr(unsigned) {
    return kDefaultValue;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006269b0, nfs::attrib::DefaultValuePtr);
NFS_DIAGNOSTIC_CODE(0x006269b0, nfs::attrib::DefaultValuePtr);
