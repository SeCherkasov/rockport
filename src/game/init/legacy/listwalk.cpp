#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The ring headed at 0x009259A4 (zMisc.obj).

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00659150, 27 bytes. Follows the link at +0x4 from the head's link
// (0x009259A8) until it comes back to the head 0x009259A4, and answers the
// node it stopped on. Cdecl, nothing on the stack, bare `ret`. The reads
// go through volatile: the answer is always the head, and without them GCC
// drops the walk the original performs.
void* WalkRing_659150() {
    void* node = Global<void* volatile>(NFS_AT(bss_009259A4, __builtin_offsetof(::nfs::copy::Bss_009259A4, field_04)));
    while (node != reinterpret_cast<void*>(NFS_AT(bss_009259A4))) {
        node = At<void* volatile>(node, 0x4);
    }
    return node;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00659150, nfs::init::WalkRing_659150);
NFS_DIAGNOSTIC_CODE(0x00659150, nfs::init::WalkRing_659150);
