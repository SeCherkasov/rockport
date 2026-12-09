#include "game/sim/model_removal_policy.h"
#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using AskFn = bool NFS_THISCALL(void* self);
using ObjectFn = void* NFS_THISCALL(void* self);

bool Found(void* object, unsigned key) {
    return static_cast<InterfaceRegistry*>(At<void*>(object, 0x4))->Find(key) != nullptr;
}

}  // namespace

// Keep the complete selection policy together; its callbacks can change the
// registry, object table, and model state observed by later checks.
__attribute__((force_align_arg_pointer))
bool ModelRemovalPolicy::CanRemove(void* object) {
    if (object == nullptr) {
        return false;
    }
    if (Found(object, CodeAddress(0x00620fe0u)) || Found(object,
        RegisteredInterface::Key<RegisteredInterface::Kind::PlaceableScenery>())) {
        return true;
    }
    if (Slot<AskFn>(object, 0x54)(object)) {
        return false;
    }
    void* const model = Slot<ObjectFn>(object, 0x50)(object);
    if (model == nullptr) {
        return false;
    }
    using ModelFn = bool(void* model);
    if (::nfs::CodeAt<ModelFn>(0x006f01e0u)(model)) {
        return true;
    }
    if (::nfs::CodeAt<ModelFn>(0x006f0240u)(
            Slot<ObjectFn>(model, 0x20)(model))) {
        return true;
    }
    return ::nfs::CodeAt<ModelFn>(0x006f0210u)(model);
}

// Native 0x006F34E0 receives its sole object in EAX and returns a byte in AL.
// Retain that required entry independently from the typed cdecl policy API.
__attribute__((naked)) bool ModelRemovalPolicyNativeEntry() {
    asm volatile("pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "mov %0, %%eax\n\t"
                 "call *%%eax\n\t"
                 "lea 4(%%esp), %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&ModelRemovalPolicy::CanRemove));
    __builtin_unreachable();
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f34e0, nfs::sim::ModelRemovalPolicyNativeEntry);
NFS_DIAGNOSTIC_CODE(0x006f34e0, nfs::sim::ModelRemovalPolicyNativeEntry);
