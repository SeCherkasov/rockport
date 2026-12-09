#include "game/math/scalar/fixed_point16_scale.h"
#include "game/world/effects/skid_clan.h"
#include "game/world/effects/skid_set.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/pools/slotpool.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
int bIsSlotPoolFull(const void* self);
using bIsSlotPoolFullFn = int(const void* self);
}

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
memory::SlotPool* SkidClanPool() {
    return static_cast<memory::SlotPool*>(NFS_OBJ(bss_009A3A00));
}
}  // namespace

// Original 0x0072EDB0: cdecl(position), full pointer, plain RET.
// Grid conversion, held sentinel, eviction and unchecked publication retain
// their original order. The two coordinate expressions are unchanged.
__attribute__((force_align_arg_pointer))
void* SkidClan::FindOrCreate(const float* where) {
    const long double xs = static_cast<long double>(where[0]) *
                           Global<const float>(::nfs::math::FixedPoint16ScaleAddress());
    const int xcell = ::nfs::math::IntegerConversion::ToInt32(xs) >> 22;
    const long double zs = static_cast<long double>(where[1]) *
                           Global<const float>(::nfs::math::FixedPoint16ScaleAddress());
    const int zcell = ::nfs::math::IntegerConversion::ToInt32(zs) >> 22;
    const unsigned key = (static_cast<unsigned>(zcell) << 16) +
                         (static_cast<unsigned>(xcell) & 0xffffu);

    unsigned char* const head = reinterpret_cast<unsigned char*>(NFS_AT(bss_009AA480));
    void* clan = At<void*>(head, 0x0);
    while (clan != head && At<unsigned>(clan, 0x10) != key) {
        clan = At<void*>(clan, 0x0);
    }
    if (clan != head) {
        At<unsigned>(clan, 0x14) = NFS_OBJ(data_008F830C);
        void* const prev = At<void*>(clan, 0x4);
        void* const next = At<void*>(clan, 0x0);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
    } else {
        if (::nfs::Named<::nfs::world::bIsSlotPoolFullFn>(&::nfs::world::bIsSlotPoolFull)(
                SkidClanPool()) != 0) {
            void* const last = NFS_OBJ(bss_009AA480, .field_04);
            void* const next = At<void*>(last, 0x0);
            void* const prev = At<void*>(last, 0x4);
            At<void*>(prev, 0x0) = next;
            At<void*>(next, 0x4) = prev;
            SkidClan::Destroy(last);
            memory::ObjPool::ReleaseObjectTo(&SkidClanPool()->objects, last);
        }
        void* const block = SkidClanPool()->Allocate();
        clan = nullptr;
        if (block != nullptr) {
            clan = SkidClan::Initialize(block, where,
                                                               key);
        }
    }
    void* const first = At<void*>(head, 0x0);
    At<void*>(head, 0x0) = clan;
    At<void*>(first, 0x4) = clan;
    At<void*>(clan, 0x4) = head;
    At<void*>(clan, 0x0) = first;
    return clan;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072edb0, nfs::world::SkidClan::FindOrCreate);
NFS_DIAGNOSTIC_CODE(0x0072edb0, nfs::world::SkidClan::FindOrCreate);
