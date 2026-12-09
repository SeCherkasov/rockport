#include "core/hook.h"
#include "core/original.h"

// The hook-at-+0x08 counterpart of ClearList_7ee350 (stl/slist.cpp), which
// Destruct_7ee6ad there reaches by address for the list at +0x00.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EE314, 44 bytes. The head's hook (+0x8 of the head, none for an
// empty list) starts a walk along the hooks -- every link points at the
// next element's hook -- nulling each link up to the first null one, which
// is left as it is; then the tail +0x4, the head +0x0 and the count +0x8
// are cleared, in that order. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL ClearList_7ee314(void* self) {
    void* const head = At<void*>(self, 0x0);
    void** hook =
        head != nullptr ? &At<void*>(head, 0x8) : static_cast<void**>(nullptr);
    if (hook != nullptr) {
        void* next = *hook;
        while (next != nullptr) {
            *hook = nullptr;
            hook = static_cast<void**>(next);
            next = *hook;
        }
    }
    At<void*>(self, 0x4) = nullptr;
    At<void*>(self, 0x0) = nullptr;
    At<unsigned>(self, 0x8) = 0u;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x007ee314, nfs::stl::ClearList_7ee314);
NFS_DIAGNOSTIC_CODE(0x007ee314, nfs::stl::ClearList_7ee314);
