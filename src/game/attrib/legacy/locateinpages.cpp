#include "game/attrib/legacy/locateinpages.h"
#include "core/field.h"
#include "core/hook.h"

// LocateInPages, zFoundation.obj.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x005C77D0. The address inside the run of pages the object describes: the
// offset walked down page by page until it fits, and taken from the page it
// stopped in. A object carrying a flat base at +0x0C answers from that instead,
// and answers nothing when the offset it is handed is zero.
char* NFS_THISCALL LocateInPages(void* self, unsigned address, unsigned offset,
                                 unsigned flat) {
    char* const direct = At<char*>(self, 0xc);
    if (direct != nullptr) {
        if (flat == 0u) {
            return nullptr;
        }
        return direct + flat;
    }
    char** const pages = At<char**>(self, 0x8);
    unsigned left =
        address - reinterpret_cast<unsigned>(pages[0]) + offset;
    const unsigned count = At<unsigned>(self, 0x0);
    unsigned page = 0u;
    if (count > 1u) {
        const unsigned* sizes = At<const unsigned*>(self, 0x4);
        for (unsigned index = 1u; index < count; ++index) {
            const unsigned size = *sizes;
            if (left < size) {
                break;
            }
            left -= size;
            ++page;
            ++sizes;
        }
    }
    return pages[page] + left;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c77d0, nfs::attrib::LocateInPages);
NFS_DIAGNOSTIC_CODE(0x005c77d0, nfs::attrib::LocateInPages);
