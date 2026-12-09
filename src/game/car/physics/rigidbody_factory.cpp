#include "game/car/physics/rigidbody.h"
#include "platform/debug_break.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::message { unsigned* RBComplexParams_TypeName(unsigned*); }
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
}

struct RigidBody::Allocation {
    RigidBodyParameters** parameterCell;
    RigidBody* result;
    volatile bool armed;
};

void RigidBody::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    // The native action reads the factory's actual argument after unwinding.
    void* const allocation =
        *reinterpret_cast<RigidBodyParameters* volatile*>(state.parameterCell);
    using FreeAllocation = void(void*, unsigned);
    CodeAt<FreeAllocation>(0x006681b0u)(allocation, 0x130u);
}

void RigidBody::AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    RigidBodyParameters* const parameters =
        *reinterpret_cast<RigidBodyParameters* volatile*>(state.parameterCell);
    const volatile RigidBodyParameterRecord* record =
        static_cast<volatile RigidBodyParameters&>(*parameters).record;
    // TypeName overwrites this factory's physical argument, not the caller's slot.
    Named<decltype(message::RBComplexParams_TypeName)>(&message::RBComplexParams_TypeName)(
        reinterpret_cast<unsigned*>(state.parameterCell));
    if (record->type != 0xa6b47facu) {
        record = nullptr;
    } else if (reinterpret_cast<unsigned>(record->name) !=
               *reinterpret_cast<const volatile Word*>(state.parameterCell)) {
        ::nfs::platform::BreakIntoDebugger();
        record = nullptr;
    }
    // A rejected record still faults at address eight, as in the native factory.
    const void* const source = At<const void*>(const_cast<const RigidBodyParameterRecord*>(record), 8);
    RigidBodyConfiguration configuration;
    // Interleaved raw transport leaves DWORD 0x0c and bytes 0x2d..0x2f untouched.
    Word first = At<Word>(source, 0);
    Word second = At<Word>(source, 4);
    At<Word>(&configuration, 0) = first;
    first = At<Word>(source, 8);
    At<Word>(&configuration, 4) = second;
    second = At<Word>(source, 0x10);
    At<Word>(&configuration, 8) = first;
    first = At<Word>(source, 0x14);
    At<Word>(&configuration, 0x10) = second;
    second = At<Word>(source, 0x18);
    At<Word>(&configuration, 0x14) = first;
    first = At<Word>(source, 0x1c);
    At<Word>(&configuration, 0x18) = second;
    second = At<Word>(source, 0x20);
    At<Word>(&configuration, 0x1c) = first;
    first = At<Word>(source, 0x24);
    At<Word>(&configuration, 0x20) = second;
    second = At<Word>(source, 0x28);
    At<Word>(&configuration, 0x24) = first;
    const unsigned char modeling = At<unsigned char>(source, 0x2c);
    At<Word>(&configuration, 0x28) = second;
    first = At<Word>(source, 0x30);
    second = At<Word>(source, 0x34);
    static_cast<volatile RigidBodyConfiguration&>(configuration).modeling = modeling;
    At<Word>(&configuration, 0x30) = first;
    At<Word>(&configuration, 0x34) = second;

    auto* const allocation = static_cast<RigidBody*>(
        memory::FastMem::Global().Allocate(0x130u, nullptr));
    *reinterpret_cast<RigidBodyParameters* volatile*>(state.parameterCell) =
        reinterpret_cast<RigidBodyParameters*>(allocation);
    state.armed = true;
    state.result = allocation;
    if (allocation != nullptr)
        state.result = allocation->Initialize(parameters, &configuration);
    // RuntimeCleanup also runs on success; ownership has passed to the body.
    state.armed = false;
}

RigidBody* RigidBody::CreateArgument(RigidBodyParameters*& parameters) {
    Allocation state{&parameters, nullptr, false};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.result;
}

RigidBody* RigidBody::Create(RigidBodyParameters* parameters) {
    return CreateArgument(parameters);
}
}  // namespace nfs::car
