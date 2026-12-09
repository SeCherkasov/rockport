#pragma once

#include <cstddef>

namespace nfs::frontend {

// RealmcIface::MemcardInterface, as its methods read it. Offsets are from
// the bodies at 0x007F3BD0, 0x007F3C41; `this` is the object itself in each.
// The size is not known.
struct RealmcIface_MemcardInterface {
    char* SetRootPath(const char* path);
    void Open(void* name, int first, int second, void* label, void* options);
    void Save(const char* name, void* header, void* buffer, void* card, int flag);
    void* field_0;
};
static_assert(offsetof(RealmcIface_MemcardInterface, field_0) == 0x0);

}  // namespace nfs::frontend
