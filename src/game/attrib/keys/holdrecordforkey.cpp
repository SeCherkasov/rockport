#include "game/attrib/collections/collection.h"
#include "game/attrib/database/attribute_class.h"
#include "core/hook.h"

namespace nfs::attrib {

// The queue operation can call out before the original reads S4. Borrow the
// actual incoming key cell, rather than capturing its value before release.
Collection* NFS_THISCALL __attribute__((naked, noipa))
Collection::SetParentByKey(Collection*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $4"
        :: "i"(&Collection::SetParentFromKeyStorage) : "memory");
}

Collection* Collection::SetParentFromKeyStorage(
    Collection* receiver, const volatile unsigned* key) {
    auto* const fields = static_cast<volatile Collection*>(receiver);
    Collection* const previous = fields->parent;
    if (previous != nullptr) {
        previous->ReleaseReference();
    }

    Collection* found = nullptr;
    auto* const owner = static_cast<Class*>(fields->owner_class);
    if (owner != nullptr) {
        // Native 45A25D loads the class self pointer before testing the key.
        Class* const root = static_cast<volatile Class*>(owner)->self;
        const unsigned wanted = *key;
        if (wanted != 0) {
            found = static_cast<Collection*>(root->collections.LookupStoredKey(wanted));
        }
    }
    fields->parent = found;
    Collection* const installed = fields->parent;
    if (installed != nullptr) {
        ++static_cast<volatile Collection*>(installed)->ref_count;
    }
    return installed;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a220, nfs::attrib::Collection::SetParentByKey);
NFS_DIAGNOSTIC_CODE(0x0045a220, nfs::attrib::Collection::SetParentByKey);
