#include "game/net/sessions/runtime_storage.h"
#include "game/containers/linked_list.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/online_connection_flow_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace connection_flow_detail;
namespace {

// These stage handlers return the current package pointer in EAX only.
// Retain distinct callback identities even where handlers read the same slot.
__attribute__((naked, noipa)) const char* UpdatePersonaStage() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F3254))) : "eax");
}

__attribute__((naked, noipa)) const char* UpdateInfoSharingStage() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F3254))) : "eax");
}

__attribute__((naked, noipa)) const char* UpdateExistingAccountStage() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F3254))) : "eax");
}

__attribute__((naked, noipa)) const char* LoginDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F3284))) : "eax");
}

__attribute__((naked, noipa)) const char* WebOfferDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F325C))) : "eax");
}

__attribute__((naked, noipa)) const char* PersonaDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F325C))) : "eax");
}

__attribute__((naked, noipa)) const char* CreateAccountDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F325C))) : "eax");
}

__attribute__((naked, noipa)) const char* InfoSharingDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F3268))) : "eax");
}

__attribute__((naked, noipa)) const char* ExistingAccountDestination() {
    asm volatile("movl %0, %%eax\n\tret"
        : : "m"(*reinterpret_cast<const char* const volatile*>(NFS_AT(data_008F325C))) : "eax");
}

}  // namespace

struct OnlineConnectionFlow::Construction {
    OnlineConnectionFlow* flow;
    unsigned firstContinuation;
    unsigned secondContinuation;
    volatile bool armed = false;
};

void OnlineConnectionFlow::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const flow = state.flow;
    auto* const fields = View(flow);
    fields->table = NFS_AT(rdata_0089E7A0, 0xc);
    fields->result = -1;
    for (unsigned i = 0; i != 11; ++i) fields->stageFlags[i] = 0;
    fields->stages.next = Anchor(flow);
    fields->stages.previous = Anchor(flow);
    fields->secondContinuation = state.secondContinuation;
    fields->firstContinuation = state.firstContinuation;
    state.armed = true;

    // The remaining non-leaf stage handlers keep their existing entries.
    flow->RegisterStage(NFS_AT(data_008F3254), CodeAddress(0x512710), CodeAddress(0x5128b0));
    flow->RegisterStage(NFS_AT(data_008F325C),
                        CodeAddress(0x512800),
                        reinterpret_cast<unsigned>(&LoginDestination));
    flow->RegisterStage(NFS_AT(data_008F3260),
                        CodeAddress(0x512820),
                        reinterpret_cast<unsigned>(&WebOfferDestination));
    flow->RegisterStage(NFS_AT(data_008F3264),
                        reinterpret_cast<unsigned>(&UpdatePersonaStage),
                        reinterpret_cast<unsigned>(&PersonaDestination));
    flow->RegisterStage(NFS_AT(data_008F3268),
                        CodeAddress(0x512850),
                        reinterpret_cast<unsigned>(&CreateAccountDestination));
    flow->RegisterStage(NFS_AT(data_008F326C),
                        reinterpret_cast<unsigned>(&UpdateInfoSharingStage),
                        reinterpret_cast<unsigned>(&InfoSharingDestination));
    flow->RegisterStage(NFS_AT(data_008F327C),
                        reinterpret_cast<unsigned>(&UpdateExistingAccountStage),
                        reinterpret_cast<unsigned>(&ExistingAccountDestination));
    flow->RegisterStage(NFS_AT(data_008F3274), CodeAddress(0x512880), CodeAddress(0x5129b0));
    flow->OpenStage(Cell<const char* volatile>(NFS_AT(data_008F3254)));
    const char* const first = static_cast<const char*>(MemberFor_56e320(Names()));
    str::CopyN(flow->firstName, first, 16);
    // CopyN may replace the global holder. Native54996E reads it again.
    const char* const second = static_cast<const char*>(MemberFor_56e360(Names()));
    str::CopyN(flow->secondName, second, 16);
    state.armed = false;
}

void OnlineConnectionFlow::ReleaseStages(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native8701F0 destroys the ring subobject, without resetting table.
        reinterpret_cast<::nfs::containers::RingLinks*>(&state.flow->stages)->ClearRuntimeNodes();
    }
}

OnlineConnectionFlow* OnlineConnectionFlow::Initialize(unsigned, unsigned firstContinuation, unsigned secondContinuation) {
    Construction state{this, firstContinuation, secondContinuation};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStages, &state);
    return this;
}

struct OnlineConnectionFlow::Allocation {
    void* const volatile* argument;
    unsigned firstContinuation;
    unsigned secondContinuation;
    OnlineConnectionFlow* block = nullptr;
    volatile bool armed = false;
};
void OnlineConnectionFlow::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    Cell<volatile unsigned>(NFS_AT(networkUseLobbies)) = 1;
    state.block = static_cast<OnlineConnectionFlow*>(memory::runtime::Allocate(sizeof(OnlineConnectionFlow)));
    state.armed = true;
    if (state.block != nullptr)
        state.block = state.block->Initialize(reinterpret_cast<unsigned>(*state.argument), state.firstContinuation, state.secondContinuation);
    state.armed = false;
    Cell<OnlineConnectionFlow* volatile>(NFS_AT(bss_0091CA68)) = state.block;
}
void OnlineConnectionFlow::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlineConnectionFlow* OnlineConnectionFlow::Start(void* const volatile& argument) {
    unsigned firstContinuation = Cell<volatile unsigned>(NFS_AT(data_008F3284));
    unsigned secondContinuation = Cell<volatile unsigned>(NFS_AT(data_008F3280));
    // Native ESI/EDI hold these before allocation and callbacks.
    asm volatile("" : "+r"(firstContinuation), "+r"(secondContinuation) : : "memory");
    Allocation state{&argument, firstContinuation, secondContinuation};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.block;
}
} // namespace nfs::frontend
