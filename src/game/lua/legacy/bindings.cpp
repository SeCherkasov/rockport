#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00603CB0. The word at +0x18 is a bit set; answer whether the mask meets it.
bool NFS_THISCALL TestMask_603cb0(void* self, unsigned mask) {
    return (mask & At<unsigned short>(self, 0x18)) != 0u;
}

// 0x00604CE0. The same word into all three fields, and the object back.
void* NFS_THISCALL Store3_604ce0(void* self, unsigned value) {
    At<unsigned>(self, 0x0) = value;
    At<unsigned>(self, 0x4) = value;
    At<unsigned>(self, 0x8) = value;
    return self;
}

// 0x00605A30. Swap the word at +0x28 of the object at +0x10 and answer the one
// that was there.
unsigned Exchange_605a30(void* owner, unsigned value) {
    void* const object = At<void*>(owner, 0x10);
    const unsigned previous = At<unsigned>(object, 0x28);
    At<unsigned>(object, 0x28) = value;
    return previous;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00603cb0, nfs::lua::TestMask_603cb0);
NFS_DIAGNOSTIC_CODE(0x00603cb0, nfs::lua::TestMask_603cb0);
NFS_BIND_CODE(0x00604ce0, nfs::lua::Store3_604ce0);
NFS_DIAGNOSTIC_CODE(0x00604ce0, nfs::lua::Store3_604ce0);
NFS_BIND_CODE(0x00605a30, nfs::lua::Exchange_605a30);
NFS_DIAGNOSTIC_CODE(0x00605a30, nfs::lua::Exchange_605a30);
