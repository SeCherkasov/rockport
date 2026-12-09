#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// LookupPlus0x20, zWorld.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x0073e580 / 0x0073e5a0 / 0x0073e5c0: vtable_008b5228 slots 6/7/8, three
// accessors over the same self+0x34 array of pointers -- note the middle one
// alone uses a one-off bound (index < 0x17 rather than <= 0x17).
void* NFS_THISCALL LookupPlus0x20(void* self, unsigned index) {
    if (index > 0x17u) {
        return nullptr;
    }
    unsigned char* elem = At<unsigned char*>(self, index * 4u + 0x34u);
    return elem + 0x20;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x0073e580, nfs::sweep03::LookupPlus0x20);
NFS_DIAGNOSTIC_CODE(0x0073e580, nfs::sweep03::LookupPlus0x20);
