#include "game/sim/physics/collision_events.h"
#include "game/sim/interface_registry.h"
#include "game/sim/dispatcher.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
struct __attribute__((may_alias)) CollisionEvents::Arguments {
    void* listener;
    void* owner;
    const char* name;
};

__attribute__((noipa, force_align_arg_pointer))
void CollisionEvents::AddIncoming(const volatile Arguments* incoming) {
    static_assert(sizeof(Arguments) == 12);
    void* const owner = incoming->owner;
    auto* const registry = *reinterpret_cast<InterfaceRegistry**>(
        static_cast<unsigned char*>(owner) + 4);
    void* const events = registry->Find(CodeAddress(0x00402830u));
    // Native reads the name and listener only after the registry callback.
    const char* const name = incoming->name;
    const unsigned source = *reinterpret_cast<const volatile unsigned*>(
        static_cast<unsigned char*>(events) + 8);
    void* const listener = incoming->listener;
    SimulationDispatcher::Current()->AddListener(
        reinterpret_cast<unsigned>(listener), source, reinterpret_cast<unsigned>(name));
}

void CollisionEvents::AddListener(void* listener, void* owner, const char* name) {
    Arguments incoming{listener, owner, name};
    AddIncoming(&incoming);
}

// Borrow all three actual caller cells across registry lookup. Cdecl RET0.
__attribute__((naked, noipa))
void CollisionEvents::AddListenerEntry(void*, void*, const char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: [body] "i"(&CollisionEvents::AddIncoming) : "memory");
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006fbea0, nfs::sim::CollisionEvents::AddListenerEntry);
NFS_DIAGNOSTIC_CODE(0x006fbea0, nfs::sim::CollisionEvents::AddListenerEntry);
