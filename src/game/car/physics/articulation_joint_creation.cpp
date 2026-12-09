#include "game/car/physics/articulation_binding.h"
#include "game/memory/legacy/memory.h"
#include "game/car/physics/two_angle_joint.h"

#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void NFS_THISCALL ListIncsize(void*, unsigned);
}

namespace nfs::car {
namespace {
using ReleaseFailedJoint = void(void*, unsigned);

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
} // namespace

struct ArticulationBinding::JointCreation {
    ArticulationBinding* binding;
    volatile unsigned* incoming;
    bool reversed = false;
    volatile int allocationCredit = -1;

    void SelectAnchorOrder() {
        const unsigned body = Held(incoming[0]);
        void* const firstBody = Held(binding->first.body);
        // 48D069..48D07C: select before the allocator can change either word.
        reversed = Held(body != reinterpret_cast<unsigned>(firstBody));
    }

    void* AllocateAndConstruct() {
        void* const allocation = Held(::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x68u, nullptr));
        incoming[0] = reinterpret_cast<unsigned>(allocation);
        asm volatile("" ::: "memory");
        allocationCredit = reversed ? 1 : 0;
        asm volatile("" ::: "memory");
        if (allocation == nullptr) return nullptr;

        // These words are loaded after allocation, in native push order.
        const unsigned tag = Held(incoming[5]);
        const unsigned axis = Held(incoming[4]);
        const unsigned secondLimit = Held(incoming[3]);
        const unsigned firstLimit = Held(incoming[2]);
        const unsigned matrix = Held(incoming[1]);
        ArticulationAnchor* const firstAnchor =
            reversed ? &binding->second : &binding->first;
        ArticulationAnchor* const secondAnchor =
            reversed ? &binding->first : &binding->second;
        return TwoAngleJoint::Construct(static_cast<TwoAngleJoint*>(allocation),
            reinterpret_cast<const void*>(matrix), firstLimit, secondLimit,
            reinterpret_cast<unsigned>(firstAnchor),
            reinterpret_cast<unsigned>(secondAnchor),
            reinterpret_cast<const float*>(axis), tag);
    }

    void PublishNodeValue(void* element, ArticulationPayloadNode*& head,
                           ArticulationPayloadNode*& previous) {
        head = Held(binding->payloadHead);
        // Native branches intentionally disagree on this aliasing boundary.
        if (reversed) {
            previous = Held(head->previous);
            incoming[5] = reinterpret_cast<unsigned>(element);
            asm volatile("" ::: "memory");
        } else {
            incoming[5] = reinterpret_cast<unsigned>(element);
            asm volatile("" ::: "memory");
            previous = Held(head->previous);
        }
    }

    void InsertNode(ArticulationPayloadNode* head,
                     ArticulationPayloadNode* previous) {
        const void* const value = const_cast<const unsigned*>(&incoming[5]);
        allocationCredit = -1;
        asm volatile("" ::: "memory");
        auto* const node = Held(reinterpret_cast<ArticulationPayloadNode*>(
            containers::NodeList::CreateValueNode(head, previous, value)));
        // The established list subobject starts at binding+40; its head/count
        // are the owner's named +44/+48 fields. Keep the proven provider ABI.
        void* const list = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(binding) + 0x40u);
        stl::ListIncsize(list, 1u);
        head->previous = node;
        ArticulationPayloadNode* const freshPrevious = node->previous;
        freshPrevious->next = node;
    }

    static void Run(void* payload) {
        auto& state = *static_cast<JointCreation*>(payload);
        state.SelectAnchorOrder();
        void* const element = Held(state.AllocateAndConstruct());
        ArticulationPayloadNode* head;
        ArticulationPayloadNode* previous;
        state.PublishNodeValue(element, head, previous);
        state.InsertNode(head, previous);
    }

    static void Unwind(void* payload) {
        auto& state = *static_cast<JointCreation*>(payload);
        if (state.allocationCredit != 0 && state.allocationCredit != 1) return;
        state.allocationCredit = -1;
        asm volatile("" ::: "memory");
        // Both native rows (8CCC18/20) move to -1 before their own action.
        // Funclets86AE00/0F read ORIGINAL S4 fresh, not a held allocation.
        void* const allocation = reinterpret_cast<void*>(state.incoming[0]);
        CodeAt<ReleaseFailedJoint>(0x00487440u)(allocation, 0x68u);
    }

    __attribute__((used, noipa, force_align_arg_pointer))
    static void Enter(ArticulationBinding* binding, volatile unsigned* incoming) {
        JointCreation state{Held(binding), incoming};
        platform::RunWithRuntimeCleanup(&Run, &Unwind, &state);
    }
};

// S4 becomes the allocation cell and S24 the element value passed by address
// to node allocation. Borrow both original homes through all callbacks.
__attribute__((naked)) void NFS_THISCALL ArticulationBinding::AddTwoAngleJoint(
    ArticulationBinding*, void*, const void*, unsigned, unsigned,
    const float*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[enter]\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $24"
                 : : [enter] "i"(&JointCreation::Enter) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048d050, nfs::car::ArticulationBinding::AddTwoAngleJoint);
NFS_DIAGNOSTIC_CODE(0x0048d050, nfs::car::ArticulationBinding::AddTwoAngleJoint);
