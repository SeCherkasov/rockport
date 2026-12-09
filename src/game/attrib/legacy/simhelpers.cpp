#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006E8500, 44 bytes. thiscall, `ret 0x4`. The sixteen-byte record at
// `index` of the Attrib array at +0x08 -- past the array's eight-byte head --
// or, past its length, the sixteen bytes of the default data area.
void* NFS_THISCALL RecordAt_6e8500(void* self, unsigned index) {
    void* const array = At<void*>(self, 0x8);
    if (index < static_cast<const Array*>(array)->Count()) {
        return static_cast<unsigned char*>(array) + index * 0x10u + 0x8;
    }
    return DefaultValuePtr(0x10u);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006e8500, nfs::attrib::RecordAt_6e8500);
NFS_DIAGNOSTIC_CODE(0x006e8500, nfs::attrib::RecordAt_6e8500);
