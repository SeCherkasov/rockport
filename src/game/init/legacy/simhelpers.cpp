#include "core/hook.h"
#include "core/original.h"

// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::leaf18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x006CA130

// One word out of one of three arrays, chosen by a code, indexed by the other
// argument. The original spells the choice as `sub eax,0x0; je`, `dec eax;
// je`, `dec eax; je`, so the codes are 0, 1 and 2 and the arrays they pick
// are +0x4450, +0x4448 and +0x4458 -- in that order, which is not the order
// they lie in.
unsigned NFS_THISCALL TableWord_6ca130(void* self, unsigned index, int which) {
    if (which == 0) {
        return At<unsigned>(self, 0x4450 + index * 4u);
    }
    if (which == 1) {
        return At<unsigned>(self, 0x4448 + index * 4u);
    }
    if (which == 2) {
        return At<unsigned>(self, 0x4458 + index * 4u);
    }
    return 0;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x006ca130, nfs::leaf18::TableWord_6ca130);
NFS_DIAGNOSTIC_CODE(0x006ca130, nfs::leaf18::TableWord_6ca130);
