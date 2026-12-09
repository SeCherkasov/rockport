#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// the head and two arguments, ret 0x8
template <unsigned Head, unsigned O1, unsigned O2>
void* NFS_THISCALL InitVtableTwo(void* self, unsigned first, unsigned second) {
    At<unsigned>(self, 0) = []() -> unsigned {
        {
            static_assert(Head == 0x008a2cc0u);
            return NFS_AT(rdata_008A2CA4, 0x1c);
        }
    }();
    At<unsigned>(self, O1) = first;
    At<unsigned>(self, O2) = second;
    return self;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x005b1860, nfs::shape::InitVtableTwo<0x8a2cc0u, 0x4u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x005b1860, nfs::shape::InitVtableTwo<0x8a2cc0u, 0x4u, 0x8u>);

}  // namespace
