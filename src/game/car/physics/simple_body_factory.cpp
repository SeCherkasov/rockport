#include "game/car/physics/simplerigidbody.h"
#include "platform/debug_break.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::message {
unsigned* RBSimpleParams_TypeName(unsigned*);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
}

struct SimpleRigidBody::Allocation {
    void** parameterCell;
    SimpleRigidBody* result;
    volatile bool armed;
};

void SimpleRigidBody::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    using FreeAllocation = void(void*, unsigned);
    void* const allocation = *static_cast<void* volatile*>(state.parameterCell);
    CodeAt<FreeAllocation>(0x006681b0u)(allocation, sizeof(SimpleRigidBody));
}

void SimpleRigidBody::AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    void* const parameters = *static_cast<void* volatile*>(state.parameterCell);
    void* block = At<void*>(parameters, 0);
    // TypeName writes the physical factory argument, not a copied local cell.
    Named<decltype(message::RBSimpleParams_TypeName)>(&message::RBSimpleParams_TypeName)(
        reinterpret_cast<unsigned*>(state.parameterCell));
    if (At<Word>(block, 4) != 0xa6b47facu) {
        block = nullptr;
    } else if (At<Word>(block, 0) !=
               *reinterpret_cast<const volatile Word*>(state.parameterCell)) {
        ::nfs::platform::BreakIntoDebugger();
        block = nullptr;
    }
    const void* const source = At<void*>(block, 8);
    // Preserve the partial scratch initialization: unk_0c is never written/read here.
    SimpleBodyConfiguration configuration;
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
    const Word third = At<Word>(source, 0x24);
    At<Word>(&configuration, 0x1c) = first;
    At<Word>(&configuration, 0x20) = second;
    At<Word>(&configuration, 0x24) = third;
    auto* const allocation = static_cast<SimpleRigidBody*>(
        memory::FastMem::Global().Allocate(sizeof(SimpleRigidBody), nullptr));
    *static_cast<void* volatile*>(state.parameterCell) = allocation;
    state.armed = true;
    state.result = allocation;
    if (allocation != nullptr) allocation->Initialize(parameters, &configuration);
    state.armed = false;
}

SimpleRigidBody* SimpleRigidBody::CreateArgument(void*& parameters) {
    Allocation state{&parameters, nullptr, false};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.result;
}

SimpleRigidBody* SimpleRigidBody::Create(void* parameters) {
    return CreateArgument(parameters);
}
}  // namespace nfs::car
