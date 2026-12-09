#include "core/hook.h"
#include "core/original.h"
#include "game/car/legacy/class_008ac754.h"

// HandleTwoKinds, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A real vtable: the object's first word is the table, and the object goes in
// ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn*>(table[offset / 4]);
}
using TakeIntSlotFn = unsigned char NFS_THISCALL(void* object, int value);

// 0x005D59F0, thiscall, one stack argument, `ret 0x4`: the lookup by the
// address of a class's own function that car/physics/vehicle_grip_query.cpp names
// nfs::stl::SortedFindValue8.
using SortedFindFn = void* NFS_THISCALL(void* map, unsigned key);
constexpr unsigned kSortedFind = 0x005D59F0u;

}  // namespace

// 0x0069CFE0, 92 bytes, thiscall, one stack argument, `ret 0x4`;
// vtable_008AC448[207].
//
// A message handler. The number it switches on is two dereferences deep --
// the argument holds a pointer, and the number is that pointer's first word --
// and the pointer being null stands for the number zero rather than for a
// refusal, which is why the original writes `xor eax,eax` on that path and
// then falls into the same comparison.
//
// Only 3 and 4 do anything, and what they do differs by the one word they
// hand on: the part found under the key 0x00403770 is told 1 for the first
// and 0 for the second. Every path answers true.
bool NFS_THISCALL HandleTwoKinds_69cfe0(void* self, void* message) {
    auto* const obj = static_cast<Class_008AC754*>(self);
    void* const payload = At<void*>(message, 0x00);
    const unsigned kind = payload != nullptr ? At<unsigned>(payload, 0x00) : 0u;

    if (kind == 3u || kind == 4u) {
        void* const map = At<void*>(obj->field_34, 0x04);
        void* const part =
            CodeAt<SortedFindFn>(kSortedFind)(map, CodeAddress(0x00403770u));
        if (part != nullptr) {
            // The slot's answer is dropped: the body says true either way.
            Slot<TakeIntSlotFn>(part, 0x04)(part, kind == 3u ? 1 : 0);
        }
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069cfe0, nfs::car::HandleTwoKinds_69cfe0);
NFS_DIAGNOSTIC_CODE(0x0069cfe0, nfs::car::HandleTwoKinds_69cfe0);
