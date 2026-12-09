#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



// FilterAndForward, zEcstasy.obj.

namespace nfs::sweep07 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep07

namespace nfs::sweep07 {
// 0x004FB840. Filters an array of up to 255 pointers down to those whose
// +0xc is non-null and whose (+0xc)->+0x84 is non-null, collecting the
// +0xc values into a 256-slot stack buffer, then forwards the buffer and
// the surviving count to sub_004FBD30 (reached via OriginalAt; its own
// internals were not restored in this batch, only its two-argument cdecl
// contract, confirmed by its three bare `ret` instructions).
int FilterAndForward(void** array, int count) {
    if (array == nullptr) {
        return 0;
    }
    if (count >= 0x100 || count < 0) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }

    void* buffer[256];
    unsigned matched = 0;
    for (int i = 0; i < count; ++i) {
        void* const a = array[i];
        if (a == nullptr) {
            continue;
        }
        void* const b = At<void*>(a, 0x0c);
        if (b == nullptr) {
            continue;
        }
        if (At<void*>(b, 0x84) == nullptr) {
            continue;
        }
        buffer[matched] = b;
        ++matched;
    }

    using FilterFn = int(void*, int);
    return ::nfs::CodeAt<FilterFn>(0x004fbd30u)(buffer, static_cast<int>(matched));
}

}  // namespace nfs::sweep07

NFS_BIND_CODE(0x004fb840, nfs::sweep07::FilterAndForward);
NFS_DIAGNOSTIC_CODE(0x004fb840, nfs::sweep07::FilterAndForward);
