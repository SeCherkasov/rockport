#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/attrib/collections/ugroup.h"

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

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::stl

namespace nfs::attrib {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

// 0x005C8140. `test BYTE PTR [ecx+4],2` then `je` -- the shift is taken when
// the bit IS set, and the plain value is the answer when it is not.
void* NFS_THISCALL Resolve_5c8140(void* self) {
    auto* const ugroup = static_cast<UGroup*>(self);
    const unsigned value = ugroup->field_c;
    if ((At<unsigned char>(self, 4) & 0x02u) != 0u) {
        return Bytes(self, 0) + value * 16u;
    }
    return reinterpret_cast<void*>(value);
}

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c8140, nfs::attrib::Resolve_5c8140);
NFS_DIAGNOSTIC_CODE(0x005c8140, nfs::attrib::Resolve_5c8140);
// Byte-for-byte copy of the body above: MSVC 7.1 re-instantiated the
// template per translation unit and never folded the duplicates.
NFS_BIND_CODE(0x005ce920, nfs::attrib::Resolve_5c8140);
NFS_DIAGNOSTIC_CODE(0x005ce920, nfs::attrib::Resolve_5c8140);
