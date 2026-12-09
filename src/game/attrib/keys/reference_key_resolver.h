#pragma once

#include "game/attrib/collections/collection_handle.h"

namespace nfs::attrib {

// Resolves the collection named by a reference attribute on a borrowed owner.
// The incoming index remains a physical argument cell across owner callbacks.
class ReferenceKeyResolver {
public:
    static unsigned ResolveBorrowed(const volatile unsigned* arguments,
                                    const volatile unsigned* attributeKey);

private:
    struct Resolution {
        void* owner;
        const volatile unsigned* index;
        const volatile unsigned* attributeKey;
        CollectionHandle* handle;
        EntryCursor cursor;
        CollectionRef reference;
        volatile bool cursorArmed;
        volatile bool referenceArmed;
        unsigned result;
    };

    static CollectionHandle* OwnerHandle(void* owner);
    static void Complete(void* payload);
    static void Finish(Resolution& resolution);
    static void ReleaseOnUnwind(void* payload);
};

}  // namespace nfs::attrib
