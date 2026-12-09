#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;

}  // namespace nfs::stl

namespace nfs::attrib {

// ======================================================= unknown ====

using nfs::b17::At;

using nfs::b17::At;

// 0x00452440.
int NFS_THISCALL Sum_452440(const void* self) {
    const void* const node = At<const void*>(self, 0x04);
    if (node == nullptr) {
        return 0;
    }
    const void* const a = At<const void*>(node, 0x14);
    const void* const b = At<const void*>(a, 0x08);
    return At<int>(b, 0x14) + At<int>(node, 0x08);
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452440, nfs::attrib::Sum_452440);
NFS_DIAGNOSTIC_CODE(0x00452440, nfs::attrib::Sum_452440);
