#include "game/world/effects/skid_set.h"
#include "game/world/effects/skid_clan.h"
#include "core/hook.h"
#include "core/original.h"


namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using Bounds72d5a0Fn = void(float* low, float* high, const float* point);
using Link72d5a0Fn = void* NFS_THISCALL(void* list, void* value);

}  // namespace

// Original 0x0072EFA0: ECX storage, maker/where/other/kind/F32 intensity,
// RET 0x14 and full original storage pointer. No new lifetime policy.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SkidSet::Initialize(void* self, void* maker,
                                    const float* where, const float* other,
                                    int kind, float intensity) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<int>(at, 0x30) = kind;
    At<void*>(at, 0x2c) = maker;
    At<unsigned>(at, 0xf0) = 0;
    At<float>(at, 0x44) = where[1];
    At<float>(at, 0x48) = where[2];
    At<unsigned>(at, 0x40) = *reinterpret_cast<const unsigned*>(where);
    ::nfs::CodeAt<Bounds72d5a0Fn>(0x0045fba0u)(
        reinterpret_cast<float*>(at + 0x60),
        reinterpret_cast<float*>(at + 0x50), where);
    At<float>(at, 0x104) = where[1];
    At<unsigned>(at, 0x100) = *reinterpret_cast<const unsigned*>(where);
    At<float>(at, 0x108) = where[2];
    void* const clan = SkidClan::FindOrCreate(where);
    At<void*>(at, 0x24) = clan;
    At<void*>(at, 0x28) = ::nfs::CodeAt<Link72d5a0Fn>(0x0072b2f0u)(
        static_cast<unsigned char*>(clan) + 0x8, self);
    SkidSet::AddSegment(self, where, other, 0,
                                                   intensity);
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072efa0, nfs::world::SkidSet::Initialize);
NFS_DIAGNOSTIC_CODE(0x0072efa0, nfs::world::SkidSet::Initialize);
