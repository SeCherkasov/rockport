#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/car/physics/articulation_binding.h"
#include "game/runtime/exit_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL SettleBindingPair_48c5d0(void*); }
namespace nfs::stl {
void NFS_THISCALL ElementFree_48ca10(void*);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned ReadPointWord(const void* point, unsigned index) {
    return static_cast<const volatile Word*>(point)[index];
}
ArticulationLink* RegistrySentinel() {
    return reinterpret_cast<ArticulationLink*>(NFS_AT(bss_0091132C));
}
ArticulationBinding* BindingOf(ArticulationLink* link) {
    if (link == nullptr) return nullptr;
    return reinterpret_cast<ArticulationBinding*>(reinterpret_cast<unsigned>(link) - 4u);
}
void FreeBinding(ArticulationBinding* binding) {
    ArticulationBinding::Destroy(binding);
    memory::FastMemFree(memory::kFastMem, binding, 0x4cu, nullptr);
}
}

void ArticulationBinding::InitializeAnchors(volatile unsigned* incoming,
                                           const void* heldFirstPoint) {
    table = NFS_AT(rdata_00895408, 0x24);
    first.table = NFS_AT(articulationJointDispatch);
    first.pointWords[0] = ReadPointWord(heldFirstPoint, 0);
    first.pointWords[1] = ReadPointWord(heldFirstPoint, 1);
    const unsigned firstZ = ReadPointWord(heldFirstPoint, 2);
    void* const heldOwner = reinterpret_cast<void*>(incoming[0]);
    first.pointWords[2] = firstZ;
    const unsigned heldFlags = incoming[4];
    first.body = heldOwner;
    first.fixed = static_cast<unsigned char>((heldFlags >> 1) & 1u);
    second.table = NFS_AT(articulationJointDispatch);
    const void* const secondPoint = reinterpret_cast<const void*>(incoming[3]);
    second.pointWords[0] = ReadPointWord(secondPoint, 0);
    second.pointWords[1] = ReadPointWord(secondPoint, 1);
    const unsigned secondZ = ReadPointWord(secondPoint, 2);
    void* const subject = reinterpret_cast<void*>(incoming[2]);
    second.pointWords[2] = secondZ;
    second.fixed = static_cast<unsigned char>(heldFlags & 1u);
    second.body = subject;
    auto& runningKey = *reinterpret_cast<volatile Word*>(NFS_AT(data_008EE4C0));
    key = runningKey;
    const unsigned nextKey = runningKey + 4u;
    runningKey = nextKey;
}

void ArticulationBinding::InitializePayloadList() {
    payloadHead = static_cast<ArticulationPayloadNode*>(
        containers::NodeList::CreateSentinel(0xcu));
    payloadCount = 0;
}

struct ArticulationBindingEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void* Construct(ArticulationBinding* binding,
                           volatile unsigned* incoming, const void* firstPoint) {
        binding->InitializeAnchors(incoming, firstPoint);
        binding->InitializePayloadList();
        return binding;
    }
};

__attribute__((naked))
void* NFS_THISCALL ArticulationBinding::Construct(ArticulationBinding*, void*,
                                                 const void*, void*, const void*, unsigned) {
    asm volatile(
        "movl 8(%%esp), %%eax\n\t"
        "leal 4(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret $20" : : [run] "i"(&ArticulationBindingEntries::Construct) : "memory");
}

void ArticulationBinding::ReleasePayloads(ArticulationPayloadNode* node,
                                           ArticulationPayloadNode* head) {
    while (node != head) {
        void* const payload = node->payload;
        if (payload != nullptr)
            memory::FastMemFree(memory::kFastMem, payload, 0x68u, nullptr);
        node = node->next;
        head = payloadHead;
    }
}

void ArticulationBinding::ResetPayloadRing(ArticulationPayloadNode* head) {
    head->next = head;
    ArticulationPayloadNode* const freshHead = payloadHead;
    freshHead->previous = freshHead;
}

struct ArticulationBinding::Destruction {
    ArticulationBinding& binding;
    ArticulationPayloadNode* first;
    ArticulationPayloadNode* head;
    volatile int listCredit = -1;
    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        state.listCredit = 0;
        state.binding.ReleasePayloads(state.first, state.head);
        // Native detaches the ring before disarming state0; retain its old
        // first node privately for the following node-free loop.
        ArticulationPayloadNode* const head = state.binding.payloadHead;
        ArticulationPayloadNode* node = head->next;
        state.binding.ResetPayloadRing(head);
        asm volatile("" ::: "memory");
        state.listCredit = -1;
        state.binding.payloadCount = 0;
        while (node != state.binding.payloadHead) {
            ArticulationPayloadNode* const next = node->next;
            memory::FastMemFree(memory::kFastMem, node, 0xcu, nullptr);
            node = next;
        }
        ArticulationPayloadNode* const tailHead = state.binding.payloadHead;
        if (tailHead != nullptr)
            memory::FastMemFree(memory::kFastMem, tailHead, 0xcu, nullptr);
        state.binding.payloadHead = nullptr;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        if (state.listCredit != 0) return;
        state.listCredit = -1;
        asm volatile("" ::: "memory");
        // Map8CCB88/action86AD80: ElementFree48CA10(self+40).
        stl::ElementFree_48ca10(reinterpret_cast<unsigned char*>(&state.binding) + 0x40);
    }
};

__attribute__((force_align_arg_pointer))
void NFS_THISCALL ArticulationBinding::Destroy(ArticulationBinding* binding) {
    binding->table = NFS_AT(rdata_00895408, 0x24);
    // The first head/node loads precede the native arm. They do not call out.
    ArticulationPayloadNode* head = binding->payloadHead;
    ArticulationPayloadNode* first = head->next;
    asm volatile("" : "+r"(head), "+r"(first) :: "memory");
    Destruction state{*binding, first, head};
    platform::RunWithRuntimeCleanup(&Destruction::Run, &Destruction::Unwind, &state);
}

ArticulationBinding* ArticulationRegistry::First() {
    return BindingOf(RegistrySentinel()->next);
}
ArticulationBinding* ArticulationRegistry::End() {
    unsigned address = NFS_AT(bss_0091132C);
    asm("" : "+r"(address));
    return reinterpret_cast<ArticulationBinding*>(address - 4u);
}
ArticulationBinding* ArticulationRegistry::Next(ArticulationBinding* binding) {
    return BindingOf(binding->registryLink.next);
}
void ArticulationRegistry::Unlink(ArticulationBinding* binding) {
    ArticulationLink* const previous = binding->registryLink.previous;
    ArticulationLink* const next = binding->registryLink.next;
    previous->next = next;
    next->previous = previous;
}
void ArticulationRegistry::Visit() {
    ArticulationBinding* binding = First();
    ArticulationBinding* const end = End();
    while (binding != end) {
        math::SettleBindingPair_48c5d0(binding);
        binding = Next(binding);
    }
}
void ArticulationRegistry::ReleaseBody(void* body) {
    ArticulationBinding* binding = First();
    ArticulationBinding* const end = End();
    while (binding != end) {
        ArticulationBinding* const next = Next(binding);
        if (binding->first.body == body || binding->second.body == body) {
            Unlink(binding);
            FreeBinding(binding);
        }
        binding = next;
    }
}
void ArticulationRegistry::Clear(ArticulationLink* sentinel) {
    ArticulationLink* entry = sentinel->next;
    while (entry != sentinel) {
        ArticulationLink* const next = entry->next;
        ArticulationLink* const previous = entry->previous;
        auto* const binding = reinterpret_cast<ArticulationBinding*>(
            reinterpret_cast<unsigned>(entry) - 4u);
        previous->next = next;
        next->previous = previous;
        if (binding != nullptr) FreeBinding(binding);
        entry = sentinel->next;
    }
}
__attribute__((force_align_arg_pointer))
int ArticulationRegistry::InitializeAtStartup() {
    ArticulationLink* const head = RegistrySentinel();
    head->next = head;
    head->previous = head;
    return runtime::ExitRegistry::RegisterAtExit([] { Clear(RegistrySentinel()); });
}
void ArticulationRegistry::LinkAtTail(ArticulationBinding* binding) {
    ArticulationLink* link = binding != nullptr ? &binding->registryLink : nullptr;
    asm volatile("" : "+r"(binding), "+r"(link) :: "memory");
    ArticulationLink* const sentinel = RegistrySentinel();
    ArticulationLink* const tail = sentinel->previous;
    tail->next = link;
    sentinel->previous = link;
    link->previous = tail;
    link->next = sentinel;
}

struct ArticulationRegistry::Creation {
    volatile unsigned* incoming;
    ArticulationBinding* volatile allocation = nullptr;
    volatile int allocationCredit = -1;
    void* result = nullptr;
    static void Run(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        void* const owner = reinterpret_cast<void*>(state.incoming[0]);
        Release(owner);
        void* const subject = reinterpret_cast<void*>(state.incoming[2]);
        Release(subject);
        auto* binding = static_cast<ArticulationBinding*>(
            memory::FastMemAlloc(memory::kFastMem, 0x4cu, nullptr));
        state.allocation = binding;
        asm volatile("" ::: "memory");
        state.allocationCredit = 0;
        if (binding != nullptr) {
            const unsigned flags = state.incoming[4];
            const void* const second = reinterpret_cast<const void*>(state.incoming[3]);
            const void* const first = reinterpret_cast<const void*>(state.incoming[1]);
            binding = static_cast<ArticulationBinding*>(ArticulationBinding::Construct(
                binding, owner, first, subject, second, flags));
        }
        asm volatile("" : "+r"(binding) :: "memory");
        LinkAtTail(binding);
        state.result = reinterpret_cast<void*>(binding->key);
        asm volatile("" ::: "memory");
        state.allocationCredit = -1;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit != 0) return;
        state.allocationCredit = -1;
        asm volatile("" ::: "memory");
        // Map8CCBD0/action86ADC0: Free487480(held allocation,4C).
        memory::FastMem::ReleaseBlock(state.allocation, 0x4cu);
    }
};

struct ArticulationRegistryEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Release(void* heldBody) {
        ArticulationRegistry::ReleaseBody(heldBody);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void* Create(volatile unsigned* incoming) {
        ArticulationRegistry::Creation state{incoming};
        platform::RunWithRuntimeCleanup(&ArticulationRegistry::Creation::Run,
                                        &ArticulationRegistry::Creation::Unwind, &state);
        return state.result;
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Forward(volatile unsigned* incoming) {
        const unsigned key = incoming[0];
        ArticulationBinding* binding = ArticulationRegistry::First();
        ArticulationBinding* const end = ArticulationRegistry::End();
        while (binding != end) {
            if (binding->key == key) {
                const unsigned sixth = incoming[6];
                const unsigned fifth = incoming[5];
                const unsigned fourth = incoming[4];
                const unsigned third = incoming[3];
                const unsigned second = incoming[2];
                const unsigned first = incoming[1];
                ArticulationBinding::AddTwoAngleJoint(
                    binding, reinterpret_cast<void*>(first),
                    reinterpret_cast<const void*>(second), third, fourth,
                    reinterpret_cast<const float*>(fifth), sixth);
                return;
            }
            binding = ArticulationRegistry::Next(binding);
        }
    }
};

__attribute__((naked))
void ArticulationRegistry::Release(void*) {
    asm volatile("movl 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&ArticulationRegistryEntries::Release) : "memory");
}
__attribute__((naked))
void* ArticulationRegistry::Create(void*, const void*, void*, const void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&ArticulationRegistryEntries::Create) : "memory");
}
__attribute__((naked))
void ArticulationRegistry::Forward(void*, void*, const void*, unsigned, unsigned,
                                   const void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&ArticulationRegistryEntries::Forward) : "memory");
}
// 0x0048CB00: native4 entry; flags are held by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL ArticulationBinding::Delete(void* storage, unsigned flags) {
    ArticulationBinding::Destroy(static_cast<ArticulationBinding*>(storage));
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x4c, nullptr);
    }
    return storage;
}

} // namespace nfs::car

NFS_BIND_CODE(0x0048c910, nfs::car::ArticulationRegistry::Visit);
NFS_DIAGNOSTIC_CODE(0x0048c910, nfs::car::ArticulationRegistry::Visit);
NFS_BIND_CODE(0x0048ca40, nfs::car::ArticulationBinding::Destroy);
NFS_DIAGNOSTIC_CODE(0x0048ca40, nfs::car::ArticulationBinding::Destroy);
NFS_BIND_CODE(0x0048cb90, nfs::car::ArticulationBinding::Construct);
NFS_DIAGNOSTIC_CODE(0x0048cb90, nfs::car::ArticulationBinding::Construct);
NFS_BIND_CODE(0x0048cd20, nfs::car::ArticulationRegistry::Release);
NFS_DIAGNOSTIC_CODE(0x0048cd20, nfs::car::ArticulationRegistry::Release);
NFS_BIND_CODE(0x0048cdd0, nfs::car::ArticulationRegistry::Create);
NFS_DIAGNOSTIC_CODE(0x0048cdd0, nfs::car::ArticulationRegistry::Create);
NFS_BIND_CODE(0x0048d1a0, nfs::car::ArticulationRegistry::Forward);
NFS_DIAGNOSTIC_CODE(0x0048d1a0, nfs::car::ArticulationRegistry::Forward);

NFS_BIND_CODE(0x0048cb00, nfs::car::ArticulationBinding::Delete);
NFS_DIAGNOSTIC_CODE(0x0048cb00, nfs::car::ArticulationBinding::Delete);

NFS_BIND_CODE(0x008851c0, nfs::car::ArticulationRegistry::InitializeAtStartup);
NFS_DIAGNOSTIC_CODE(0x008851c0, nfs::car::ArticulationRegistry::InitializeAtStartup);
