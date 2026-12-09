#include "core/original_data/shared/online_mixed_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// walk a list from [ecx+Head] until [node+Key] matches, or the list ends
template <unsigned Head, unsigned Key, unsigned Next>
void* NFS_THISCALL FindInList(void* self, void* key) {
    void* node = At<void*>(self, Head);
    while (node != nullptr) {
        if (At<void*>(node, Key) == key) {
            break;
        }
        node = At<void*>(node, Next);
    }
    return node;
}

// an empty ring at [ecx+Ring], a flag, the head and one more constant
template <unsigned Ring, unsigned Flag, auto Head, unsigned Off,
          unsigned Value>
void* NFS_THISCALL InitRing(void* self) {
    unsigned char* ring = static_cast<unsigned char*>(self) + Ring;
    At<void*>(ring, 0) = ring;
    At<void*>(ring, 4) = ring;
    At<unsigned char>(self, Flag) = 1u;
    At<unsigned>(self, 0) = Head.Address();
    At<unsigned>(self, Off) = Value;
    return self;
}

// like DerefOrSelf, and then back by Back unless the answer came out null
template <unsigned Off, unsigned Back>
void* NFS_THISCALL DerefOrSelfBack(void* self, void* other) {
    unsigned char* found =
        static_cast<unsigned char*>(At<void*>(other, Off));
    if (found == self) {
        found = static_cast<unsigned char*>(At<void*>(self, Off));
    }
    return found == nullptr ? nullptr : found + Back;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x00519d50, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);
NFS_DIAGNOSTIC_CODE(0x00519d50, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);
NFS_BIND_CODE(0x0053aa30, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(rdata_0089DF90), 0x18u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0053aa30, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(rdata_0089DF90), 0x18u, 0x0u>);
NFS_BIND_CODE(0x0053f510, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(onlinePlayerOptionsRingDispatch), 0x18u, 0xffffffffu>);
NFS_DIAGNOSTIC_CODE(0x0053f510, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(onlinePlayerOptionsRingDispatch), 0x18u, 0xffffffffu>);
NFS_BIND_CODE(0x005405a0, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(rdata_0089E29C), 0x38u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x005405a0, nfs::shape2::InitRing<0xcu, 0x14u, NFS_COPY_LOCATION(rdata_0089E29C), 0x38u, 0x0u>);
NFS_BIND_CODE(0x005b1380, nfs::shape2::FindInList<0x3cu, 0xcu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x005b1380, nfs::shape2::FindInList<0x3cu, 0xcu, 0x4u>);
NFS_BIND_CODE(0x005b2c30, nfs::shape2::FindInList<0x8u, 0x24u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x005b2c30, nfs::shape2::FindInList<0x8u, 0x24u, 0x4u>);

}  // namespace
