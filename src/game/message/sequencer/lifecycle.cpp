#include "game/message/events/original_event_tables.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/scalar_deleting_storage.h"

#include "core/hook.h"
#include "game/containers/pair_array.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/registered_interface.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "platform/runtime_cleanup.h"
#include "game/array/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace nfs::stl {
struct Pair;
struct PairVector;
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
Pair* NFS_THISCALL EraseRange(PairVector*, Pair*, Pair*);
}
namespace nfs::message {
namespace detail {
constinit EventClientDecompressionStorage eventClientDecompressionStorage{};
}

namespace {
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using SequenceResourceTree = stl::TreeOf<stl::Node18Stl>;
using SequenceResourceNode = stl::NodeOf<stl::Node18Stl>;
static_assert(sizeof(SequenceResourceNode) == 0x18);
static_assert(offsetof(SequenceResourceNode, is_nil) == 0x15);

SequenceResourceTree* SequenceResourceRegistry() {
    return reinterpret_cast<SequenceResourceTree*>(NFS_AT(bss_00920418));
}
void ReleaseSequenceResources() {
    stl::Tidy<stl::Node18Stl>(SequenceResourceRegistry());
}
__attribute__((force_align_arg_pointer))
int InitializeSequenceResources() {
    auto* const storage =
        reinterpret_cast<containers::OrderedTreeStorage*>(SequenceResourceRegistry());
    storage->ConstructEmpty({&containers::AllocateSentinel_63fe90,
                             offsetof(SequenceResourceNode, is_nil)});
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSequenceResources);
}

const char* SystemAllocationTag() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A7EB0));
}
struct __attribute__((may_alias)) DefinitionTable {
    unsigned unk_00;
    volatile unsigned count;
};
struct ClientOperation {
    EventClient* client;
    bool detachOwner;
};
void DetachClient(void* payload) {
    auto& operation = *static_cast<ClientOperation*>(payload);
    if (!operation.detachOwner) return;
    operation.detachOwner = false;
    // Reuse the common base's fresh owner read and removal operation.
    sim::RegisteredInterface::ReleaseStorage(operation.client);
}
void AssignClientId(void* payload) {
    auto& operation = *static_cast<ClientOperation*>(payload);
    EventClient::PublishId(&operation.client->id);
    operation.client->table = NFS_AT(eventClientDispatch);
    operation.detachOwner = false;
}
void EraseClientId(void* payload) {
    auto& operation = *static_cast<ClientOperation*>(payload);
    const unsigned id = operation.client->id;
    auto& clients = EventClientRegistry();
    const volatile auto& live = clients;
    const unsigned count = static_cast<unsigned>(live.count);
    const unsigned first = reinterpret_cast<unsigned>(live.data);
    operation.detachOwner = true;
    void* const found = stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first), reinterpret_cast<void*>(first + count * 8u), id);
    const unsigned next = reinterpret_cast<unsigned>(found) + 8u;
    stl::EraseRange(reinterpret_cast<stl::PairVector*>(&clients),
                   static_cast<stl::Pair*>(found), reinterpret_cast<stl::Pair*>(next));
}

struct SequencerOperation {
    EventSequencer* sequencer;
    EventSequencerConstruction* incoming;
    // -1 disarmed; 0 embedded registry; 1 client plus embedded registry.
    int credit;
    bool constructing;
};
void ReleaseEmbeddedRegistry(void* payload) {
    auto& operation = *static_cast<SequencerOperation*>(payload);
    operation.credit = -1;
    const unsigned self = reinterpret_cast<unsigned>(operation.sequencer);
    const unsigned list = !operation.constructing && self == 0 ? 0 : self + 12u;
    stl::ReleaseFastEightByteVectorStorage(reinterpret_cast<void*>(list));
}
void ReleaseClient(void* payload) {
    static_cast<SequencerOperation*>(payload)->sequencer->client.Destroy();
}
void UnwindSequencer(void* payload) {
    auto& operation = *static_cast<SequencerOperation*>(payload);
    if (operation.credit == 1) {
        operation.credit = 0;
        // The registry remains owned even if client teardown itself throws.
        platform::RunWithRuntimeCleanup(ReleaseClient, ReleaseEmbeddedRegistry, &operation);
    } else if (operation.credit == 0) {
        ReleaseEmbeddedRegistry(&operation);
    }
}
void InitializeSystems(void* payload) {
    auto& operation = *static_cast<SequencerOperation*>(payload);
    auto* const self = operation.sequencer;
    auto* const fields = static_cast<volatile EventSequencer*>(self);
    auto& incoming = *operation.incoming;
    void* owner = incoming.owner;
    if (owner == nullptr)
        owner = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) != 0 ?
                                        reinterpret_cast<unsigned>(self) + 12u : 0);
    self->client.Initialize(static_cast<sim::InterfaceRegistry*>(owner));

    void* const definition = incoming.definition;
    const unsigned name = incoming.name;
    fields->name = name;
    self->client.table = NFS_AT(rdata_008A7EC8);
    fields->definition = definition;
    auto& table = *static_cast<DefinitionTable*>(definition);
    const unsigned count = table.count;
    fields->systemCount = count;
    fields->publishFlag = 0;
    const unsigned freshCount = table.count;
    const unsigned definitions = reinterpret_cast<unsigned>(definition) + 8u + freshCount * 4u;
    operation.credit = 1;
    auto* const block = static_cast<unsigned char*>(
        memory::FastMem::Global().Allocate(count << 6, SystemAllocationTag()));
    // Native EBX is captured here, after Allocate, and held through all resets.
    const unsigned rate = incoming.rateBits;
    if (block != nullptr) {
        auto* const system = reinterpret_cast<volatile EventSequencerSystem*>(block);
        system->definition = At<SequencerDefinition*>(definitions);
        system->owner = self;
        system->activeSpan = nullptr;
        // The accepted Reset owns its single rate word; native first is unused.
        const_cast<EventSequencerSystem*>(system)->Reset(rate);
    }
    const unsigned initialCount = fields->systemCount;
    fields->systemsStorage = block;
    if (initialCount > 1u) {
        unsigned index = 1;
        // Native reuses the ORIGINAL owner formal as the byte-offset scratch.
        incoming.owner = reinterpret_cast<void*>(64u);
        do {
            const unsigned base = reinterpret_cast<unsigned>(fields->systemsStorage);
            const unsigned offset = reinterpret_cast<unsigned>(incoming.owner);
            const unsigned address = base + offset;
            if (address != 0) {
                auto* const system = reinterpret_cast<volatile EventSequencerSystem*>(address);
                SequencerDefinition* const definition = At<SequencerDefinition*>(definitions + index * 4u);
                system->owner = self;
                system->definition = definition;
                system->activeSpan = nullptr;
                const_cast<EventSequencerSystem*>(system)->Reset(rate);
            }
            const unsigned nextOffset = reinterpret_cast<unsigned>(incoming.owner) + 64u;
            const unsigned count = fields->systemCount;
            ++index;
            incoming.owner = reinterpret_cast<void*>(nextOffset);
            if (index >= count) break;
        } while (true);
    }
    operation.credit = -1;
}
void DestroySystems(void* payload) {
    auto& operation = *static_cast<SequencerOperation*>(payload);
    auto* const self = operation.sequencer;
    auto* const fields = static_cast<volatile EventSequencer*>(self);
    self->client.table = NFS_AT(rdata_008A7EC8);
    unsigned count = fields->systemCount;
    operation.credit = 1;
    unsigned index = 0;
    unsigned offset = 0;
    while (index < count) {
        const unsigned base = reinterpret_cast<unsigned>(fields->systemsStorage);
        reinterpret_cast<EventSequencerSystem*>(base + offset)->Unregister();
        count = fields->systemCount;
        ++index;
        offset += 64u;
    }
    count = fields->systemCount;
    auto* const block = fields->systemsStorage;
    memory::FastMem::Global().Free(block, count << 6, SystemAllocationTag());
    operation.credit = 0;
    self->client.Destroy();
    operation.credit = -1;
    stl::ReleaseFastEightByteVectorStorage(&self->interfaces);
}

// Native source table can contain a relative definition pointer in word+C.
void* ResolveDefinition(EventSequencerResource* resource) {
    auto* const live = static_cast<volatile EventSequencerResource*>(resource);
    const unsigned char flags = reinterpret_cast<volatile unsigned char*>(resource)[4];
    unsigned address = live->definitionOffset;
    if ((flags & 2u) != 0) address += reinterpret_cast<unsigned>(resource);
    return reinterpret_cast<void*>(address);
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void StartCreated(EventSequencer* self, unsigned callbacks, unsigned when, unsigned first) {
    asm volatile("push $2\n\tpush $0\n\tpush %[first]\n\tpush %[when]\n\t"
                 "mov %[self],%%ecx\n\tmov %[callbacks],%%edx\n\tcall *52(%%edx)"
                 : : [self] "m"(self), [callbacks] "m"(callbacks),
                     [when] "m"(when), [first] "m"(first)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
struct FactoryOperation {
    EventSequencerCreation* incoming;
    void* raw;
    EventSequencer* made;
    unsigned first;
    bool armed;
};
void ReleaseFactory(void* payload) {
    auto& operation = *static_cast<FactoryOperation*>(payload);
    if (!operation.armed) return;
    operation.armed = false;
    memory::FastMem::ReleaseBlock(operation.raw, 0x30);
}
void BuildAndStart(void* payload) {
    auto& operation = *static_cast<FactoryOperation*>(payload);
    auto& incoming = *operation.incoming;
    if (operation.raw != nullptr) {
        EventSequencerResource* const resource = incoming.resource;
        void* const definition = ResolveDefinition(resource);
        const unsigned rate = incoming.rateBits;
        void* const owner = incoming.owner;
        const unsigned name = incoming.name;
        operation.made = static_cast<EventSequencer*>(init::Construct_6451a0(
            operation.raw, owner, name, definition, operation.first, rate));
    }
    const unsigned when = At<unsigned>(NFS_AT(bss_00920460));
    const unsigned callbacks = operation.made->client.table;
    operation.armed = false;
    // Like native, an allocation failure still attempts the virtual start.
    StartCreated(operation.made, callbacks, when, operation.first);
}

__attribute__((noipa, force_align_arg_pointer))
EventClient* InitializeClientIncoming(
    EventClient* self, sim::InterfaceRegistry* const volatile* incoming) {
    self->Initialize(*incoming);
    return self;
}
EventSequencer* ConstructIncoming(EventSequencer* self, EventSequencerConstruction* incoming) {
    self->Initialize(*incoming);
    return self;
}
EventSequencer* MakeIncoming(EventSequencerCreation* incoming) {
    return EventSequencer::Create(*incoming);
}
EventSequencer* MakeKeyIncoming(EventSequencerKeyCreation* incoming) {
    return EventSequencer::CreateByKey(*incoming);
}
} // namespace

unsigned __attribute__((no_icf)) EventClient::RegistryIdentity() {
    return reinterpret_cast<unsigned>(&EventClient::RegistryIdentity);
}

void EventClientDecompressionStorage::EnsureClientRoom() {
    if (clients.count < 0) std::abort();
    const auto count = static_cast<unsigned>(clients.count);
    if (count < clients.capacity) return;

    // Lookup and erase still measure a span with signed 32-bit differences.
    constexpr unsigned kMaxPairs =
        std::numeric_limits<std::ptrdiff_t>::max() / (2 * sizeof(unsigned));
    if (count >= kMaxPairs || clients.capacity < kClientCapacity ||
        count != clients.capacity || clients.data == nullptr) {
        std::abort();
    }
    const unsigned capacity = std::min(kMaxPairs, count + count / 2);
    const std::size_t bytes = capacity * 2 * sizeof(unsigned);
    unsigned* const previous = clients.data;
    if (previous == words) {
        auto* const expanded = static_cast<unsigned*>(std::malloc(bytes));
        if (expanded == nullptr) std::abort();
        std::memcpy(expanded, words, kClientWords * sizeof(unsigned));
        clients.data = expanded;
    } else {
        auto* const expanded = static_cast<unsigned*>(std::realloc(previous, bytes));
        if (expanded == nullptr) std::abort();
        clients.data = expanded;
    }
    clients.capacity = capacity;
}

void EventClientDecompressionStorage::ReleaseClientOverflow() {
    if (clients.data != nullptr && clients.data != words) {
        std::free(clients.data);
        clients.data = words;
    }
}

volatile unsigned* NFS_THISCALL __attribute__((force_align_arg_pointer))
EventClient::PublishId(volatile unsigned* id) {
    volatile unsigned& counter = At<unsigned>(NFS_AT(bss_00920468));
    const unsigned next = counter + 1u;
    counter = next;
    *id = next;

    auto& clients = EventClientRegistry();
    const unsigned client = reinterpret_cast<unsigned>(id) - offsetof(EventClient, id);
    if (static_cast<unsigned>(clients.count) >= clients.capacity) {
        detail::eventClientDecompressionStorage.EnsureClientRoom();
    }
    clients.Append(next, client);
    return id;
}

void EventClient::Initialize(sim::InterfaceRegistry* registry) {
    table = NFS_AT(sharedUnitAndBaseInterface, 4);
    owner = registry;
    registry->Insert(RegistryIdentity(), this);
    ClientOperation operation{this, true};
    platform::RunWithRuntimeCleanup(AssignClientId, DetachClient, &operation);
}
void EventClient::Destroy() {
    table = NFS_AT(eventClientDispatch);
    ClientOperation operation{this, false};
    platform::RunWithRuntimeCleanup(EraseClientId, DetachClient, &operation);
}
void EventSequencer::Initialize(EventSequencerConstruction& incoming) {
    sim::InterfaceRegistry::Initialize(&interfaces, 0);
    SequencerOperation operation{this, &incoming, 0, true};
    platform::RunWithRuntimeCleanup(InitializeSystems, UnwindSequencer, &operation);
}
namespace {

EventSequencer* __attribute__((noipa, force_align_arg_pointer)) DeleteStorage(
    EventSequencer* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(EventSequencer), nullptr);
    }
    return self;
}

}  // namespace

// Keep the incoming flags byte live until destruction returns.
EventSequencer* NFS_THISCALL EventSequencer::Delete(EventSequencer*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: "i"(&DeleteStorage) : "memory");
}

void EventSequencer::Destroy() {
    SequencerOperation operation{this, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(DestroySystems, UnwindSequencer, &operation);
}
EventSequencer* EventSequencer::Create(EventSequencerCreation& incoming) {
    void* const raw = memory::FastMem::Global().Allocate(0x30, nullptr);
    const unsigned first = incoming.first;
    FactoryOperation operation{&incoming, raw, nullptr, first, true};
    platform::RunWithRuntimeCleanup(BuildAndStart, ReleaseFactory, &operation);
    return operation.made;
}
EventSequencer* EventSequencer::CreateByKey(EventSequencerKeyCreation& incoming) {
    using Traits = stl::Node18;
    auto* const registry = SequenceResourceRegistry();
    stl::NodeOf<Traits>* node;
    stl::Find<Traits>(registry, &node, const_cast<const unsigned*>(&incoming.key));
    if (node == At<SequenceResourceNode*>(reinterpret_cast<unsigned>(registry) +
                                        offsetof(SequenceResourceTree, head))) return nullptr;
    auto* const resource = At<EventSequencerResource*>(reinterpret_cast<unsigned>(node) + 16u);
    if (resource == nullptr) return nullptr;
    const unsigned rate = incoming.rateBits;
    const unsigned first = incoming.first;
    void* const owner = incoming.owner;
    const unsigned name = incoming.name;
    return static_cast<EventSequencer*>(init::Make_645940(owner, name, resource, first, rate));
}
// 643BE0: ECX client, one borrowed S4 registry pointer, full self in EAX.
__attribute__((naked, noipa)) EventClient* NFS_THISCALL EventClient::InitializeEntry(
    EventClient*, sim::InterfaceRegistry*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&InitializeClientIncoming) : "memory");
}
} // namespace nfs::message

namespace nfs::init {
__attribute__((naked, noipa)) void* NFS_THISCALL Construct_6451a0(
    void*, void*, unsigned, void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                 : : "i"(&message::ConstructIncoming));
}
void NFS_THISCALL Destroy_645540(void* self) {
    static_cast<message::EventSequencer*>(self)->Destroy();
}
__attribute__((naked, noipa)) void* Make_645940(void*, unsigned, void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&message::MakeIncoming));
}
__attribute__((naked, noipa)) void* MakeByKey_6459e0(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tlea 8(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&message::MakeKeyIncoming));
}
void NFS_THISCALL DestroyEventClient(void* self) {
    static_cast<message::EventClient*>(self)->Destroy();
}
} // namespace nfs::init

NFS_BIND_CODE(0x006451a0, nfs::init::Construct_6451a0);
NFS_DIAGNOSTIC_CODE(0x006451a0, nfs::init::Construct_6451a0);
NFS_BIND_CODE(0x00645540, nfs::init::Destroy_645540);
NFS_DIAGNOSTIC_CODE(0x00645540, nfs::init::Destroy_645540);
NFS_BIND_CODE(0x00645940, nfs::init::Make_645940);
NFS_DIAGNOSTIC_CODE(0x00645940, nfs::init::Make_645940);
NFS_BIND_CODE(0x006459e0, nfs::init::MakeByKey_6459e0);
NFS_DIAGNOSTIC_CODE(0x006459e0, nfs::init::MakeByKey_6459e0);
NFS_BIND_CODE(0x00620fc0, nfs::message::EventClient::RegistryIdentity);
NFS_DIAGNOSTIC_CODE(0x00620fc0, nfs::message::EventClient::RegistryIdentity);
NFS_BIND_CODE(0x0063f9f0, nfs::message::EventClient::PublishId);
NFS_DIAGNOSTIC_CODE(0x0063f9f0, nfs::message::EventClient::PublishId);
NFS_BIND_CODE(0x00643be0, nfs::message::EventClient::InitializeEntry);
NFS_DIAGNOSTIC_CODE(0x00643be0, nfs::message::EventClient::InitializeEntry);
NFS_BIND_CODE(0x00643b60, nfs::init::DestroyEventClient);
NFS_DIAGNOSTIC_CODE(0x00643b60, nfs::init::DestroyEventClient);
NFS_BIND_CODE(0x00645510, nfs::message::EventSequencer::Delete);
NFS_DIAGNOSTIC_CODE(0x00645510, nfs::message::EventSequencer::Delete);

NFS_BIND_CODE(0x00643c40,
    nfs::memory::DeleteOwnedStorage<0x00643c40, &nfs::init::DestroyEventClient>);
NFS_DIAGNOSTIC_CODE(0x00643c40,
    nfs::memory::DeleteOwnedStorage<0x00643c40, &nfs::init::DestroyEventClient>);

NFS_BIND_CODE(0x00886ae0, nfs::message::InitializeSequenceResources);
NFS_DIAGNOSTIC_CODE(0x00886ae0, nfs::message::InitializeSequenceResources);
