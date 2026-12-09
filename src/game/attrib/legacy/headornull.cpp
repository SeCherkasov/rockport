#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::b16 {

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

}  // namespace nfs::b16


namespace nfs::attrib {

// =========================================================== unknown ====

using nfs::b16::At;

// 0x00452D00. The head of the list at +8, but only when the list is not empty.
// Empty is spelled two ways here: no list at all, or a list whose forward and
// back pointers meet -- and the second test is skipped entirely when bit 4 of
// the byte at +0xB is set.
void* NFS_THISCALL HeadOrNull_452d00(void* self) {
    void* const list = At<void*>(self, 8);
    if (list == nullptr) {
        return nullptr;
    }
    if ((At<unsigned char>(list, 0xb) & 0x10u) == 0u &&
        At<void*>(list, 4) == list) {
        return nullptr;
    }
    return At<void*>(list, 0);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452d00, nfs::attrib::HeadOrNull_452d00);
NFS_DIAGNOSTIC_CODE(0x00452d00, nfs::attrib::HeadOrNull_452d00);
