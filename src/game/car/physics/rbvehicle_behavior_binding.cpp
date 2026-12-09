#include "game/car/physics/rbvehicle.h"

#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using ResolveOwner = void* NFS_THISCALL(void*);

struct __attribute__((may_alias)) MotionBehaviorOwner {
    unsigned unknown0;
    void* volatile registry;
};
static_assert(offsetof(MotionBehaviorOwner, registry) == 4);
static_assert(sizeof(MotionBehaviorOwner) == 8);

unsigned MessageIdentifier(const void* message) {
    unsigned identifier = *static_cast<const volatile Word*>(message);
    __asm__ volatile("" : "+r"(identifier) : : "memory");
    return identifier;
}
}  // namespace

void* RBVehicle::ResolveMotionBehaviorOwner() {
    const unsigned heldTable = interfaceTable_48;
    void* const motion = reinterpret_cast<unsigned char*>(this) + 0x48;
    const unsigned method = *reinterpret_cast<const volatile Word*>(heldTable + 4);
    return reinterpret_cast<ResolveOwner*>(method)(motion);
}

// 0x0069AF10: resolve through the motion interface only for this message.
void RBVehicle::RefreshBehaviorBinding(const void* message) {
    const unsigned identifier = MessageIdentifier(message);
    const unsigned event = *reinterpret_cast<const volatile Word*>(
        NFS_AT_INT(bss_0092C658));
    if (identifier != event) {
        return;
    }
    auto* const owner = static_cast<MotionBehaviorOwner*>(ResolveMotionBehaviorOwner());
    void* const registry = owner->registry;
    boundVehicleInterface = stl::SortedFindValue8(registry, CodeAddress(0x404040));
}

void NFS_THISCALL RBVehicle::RefreshBehaviorBindingEntry(
    void* self, const void* message) {
    static_cast<RBVehicle*>(self)->RefreshBehaviorBinding(message);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069af10, nfs::car::RBVehicle::RefreshBehaviorBindingEntry);
NFS_DIAGNOSTIC_CODE(0x0069af10, nfs::car::RBVehicle::RefreshBehaviorBindingEntry);
