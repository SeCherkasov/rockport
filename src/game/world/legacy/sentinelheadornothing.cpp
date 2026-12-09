#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// SentinelHeadOrNothing, zWorld.obj.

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

// 0x00740420: `self` is a sentinel-list head. A null key returns the first
// node; a non-null key walks to the end (nothing in the body ever compares a
// node to the key), which always lands back on the sentinel.
void* NFS_THISCALL SentinelHeadOrNothing(void* self, void* key) {
    void* head = At<void*>(self, 0);
    if (head == self) {
        return nullptr;
    }
    if (key == nullptr) {
        return head;
    }
    return nullptr;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00740420, nfs::sweep03::SentinelHeadOrNothing);
NFS_DIAGNOSTIC_CODE(0x00740420, nfs::sweep03::SentinelHeadOrNothing);
