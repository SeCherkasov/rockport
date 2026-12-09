#include "game/world/effects/skid_clan.h"
#include "game/world/effects/skid_set.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/pooled_list_nodes.h"

namespace nfs::world {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Bounds72d5a0Fn = void(float* low, float* high, const float* point);
}  // namespace

// Original 0x0072D5A0: ECX storage, no explicit words, void, RET 0.
// Retain both loops and the inherited unwind-only policy without new credits.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SkidClan::Destroy(void* self) {
    unsigned char* const list = static_cast<unsigned char*>(self) + 0x8;
    while (At<void*>(list, 0x0) != list) {
        void* const set = At<void*>(At<void*>(list, 0x0), 0x8);
        SkidSet::ReleasePooled(set);
    }
    for (void* node = At<void*>(list, 0x0); node != list;
         node = At<void*>(list, 0x0)) {
        void* const after = At<void*>(node, 0x0);
        void* const before = At<void*>(node, 0x4);
        At<void*>(before, 0x0) = after;
        At<void*>(after, 0x4) = before;
        ::nfs::memory::PooledListNodes::Release(node);
    }
}

// Original 0x0072E7C0: ECX storage, position/key, full self, RET 8.
// The original raw X word and separate F32 Y/Z writes stay distinct.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SkidClan::Initialize(void* self, const float* where,
                                    unsigned key) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const list = at + 0x8;
    At<void*>(list, 0x0) = list;
    At<void*>(list, 0x4) = list;
    At<float>(at, 0x24) = where[1];
    At<unsigned>(at, 0x20) = *reinterpret_cast<const unsigned*>(where);
    At<float>(at, 0x28) = where[2];
    At<unsigned>(at, 0x10) = key;
    ::nfs::CodeAt<Bounds72d5a0Fn>(0x0045fba0u)(
        reinterpret_cast<float*>(at + 0x30),
        reinterpret_cast<float*>(at + 0x40), where);
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072d5a0, nfs::world::SkidClan::Destroy);
NFS_DIAGNOSTIC_CODE(0x0072d5a0, nfs::world::SkidClan::Destroy);

NFS_BIND_CODE(0x0072e7c0, nfs::world::SkidClan::Initialize);
NFS_DIAGNOSTIC_CODE(0x0072e7c0, nfs::world::SkidClan::Initialize);
