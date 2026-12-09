#pragma once

#include "core/original.h"

namespace nfs::file {

// Sections borrow texture slots from their groups. Their dependency nodes are
// owned separately by the pool and rebuilt when the section's owners change.
class SectionTextureBindings final {
public:
    static void* NFS_THISCALL PushDependency(void* head, void* value);
    static void Clear(void* section);
    static void Rebuild(void* section);
    static void Relocate(void* owner, void* moved);
    static void NotifyOwner(void* owner, void* other, unsigned char attaching);
};

}  // namespace nfs::file
