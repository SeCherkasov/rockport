#include "game/ai/avoidance/avoidable.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {
namespace {

constexpr unsigned kNodeSize = sizeof(containers::RingValueNode);

containers::NodeList& AvoidanceRegistryStorage() {
    return *reinterpret_cast<containers::NodeList*>(NFS_AT(data_0090D73C));
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
containers::NodeList* NFS_THISCALL ConstructAvoidanceRegistry(containers::NodeList* list) {
    list->Initialize(kNodeSize);
    return list;
}
void ReleaseAvoidanceRegistry() { AvoidanceRegistryStorage().DestroyCapturedStorage(); }
int InitializeAvoidanceRegistry() {
    ConstructAvoidanceRegistry(&AvoidanceRegistryStorage());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAvoidanceRegistry);
}

void RemoveNode(containers::NodeList& list, containers::RingLinks* node) {
    static_cast<containers::RingLinks*>(node->previous)->next = node->next;
    static_cast<containers::RingLinks*>(node->next)->previous = node->previous;
    memory::FastMem::Global().Free(node, kNodeSize, nullptr);
    --list.size;
}

Avoidable* Value(containers::RingLinks* node) {
    return reinterpret_cast<Avoidable*>(
        reinterpret_cast<containers::RingValueNode*>(node)->value);
}

struct OverlapNodes {
    static containers::RingLinks* Buynode(void*, containers::RingLinks* next,
                                         containers::RingLinks* previous,
                                         const void* value) {
        return reinterpret_cast<containers::RingLinks*>(
            containers::NodeList::CreateValueNode(next, previous, value));
    }
    static void Incsize(containers::NodeList* list, unsigned amount) {
        list->AddSize(amount);
    }
};

}  // namespace

struct Avoidable::Lifetime {
    Avoidable* self;
    void* const* ownerArgument;
    volatile bool armed;
};

void Avoidable::ReleaseList(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.armed) return;
    state.armed = false;
    auto& list = state.self->overlaps;
    // Native unwind funclets 0x00868DD0 / 0x008684F0 use captured-head drain.
    list.DrainCaptured(kNodeSize);
    if (list.head != nullptr)
        memory::FastMem::Global().Free(list.head, kNodeSize, nullptr);
    list.head = nullptr;
}

void Avoidable::Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *state.self;
    self.vtable = NFS_AT(rdata_00891990);
    self.proxy = nullptr;
    self.overlaps.Initialize(kNodeSize);
    self.owner = *static_cast<void* const volatile*>(state.ownerArgument);
    state.armed = true;
    AvoidanceSystem::Register(&self);
    state.armed = false;
}

Avoidable* Avoidable::Initialize(void* vehicle) {
    return InitializeArgument(vehicle);
}

Avoidable* Avoidable::InitializeArgument(void* const& vehicle) {
    Lifetime state{this, &vehicle, false};
    platform::RunWithRuntimeCleanup(Construct, ReleaseList, &state);
    return this;
}

void Avoidable::RemoveReferences() {
    auto* const sentinel = overlaps.head;
    auto* node = static_cast<containers::RingLinks*>(sentinel->next);
    if (node != sentinel) {
        do {
            Avoidable* const other = Value(node);
            auto* const otherSentinel = other->overlaps.head;
            auto* match = static_cast<containers::RingLinks*>(otherSentinel->next);
            while (match != otherSentinel) {
                if (Value(match) == this) break;
                match = static_cast<containers::RingLinks*>(match->next);
            }
            if (match != other->overlaps.head) RemoveNode(other->overlaps, match);
            node = static_cast<containers::RingLinks*>(node->next);
        } while (node != overlaps.head);
    }
}

void Avoidable::Destruct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *state.self;
    self.vtable = NFS_AT(rdata_00891990);
    state.armed = true;
    self.RemoveReferences();
    AvoidanceSystem::Unregister(&self);
    SweepProxy* const proxy = self.proxy;
    if (proxy != nullptr) {
        proxy->Detach();
        memory::FastMem::Global().Free(proxy, sizeof(SweepProxy), nullptr);
    }

    // Native 0x00431A6C..7C detaches before disarming, then frees every cell.
    auto* const sentinel = self.overlaps.head;
    auto* node = static_cast<containers::RingLinks*>(sentinel->next);
    sentinel->next = sentinel;
    self.overlaps.head->previous = self.overlaps.head;
    self.overlaps.size = 0;
    state.armed = false;
    while (node != self.overlaps.head) {
        void* const next = node->next;
        memory::FastMem::Global().Free(node, kNodeSize, nullptr);
        node = static_cast<containers::RingLinks*>(next);
    }
    if (self.overlaps.head != nullptr)
        memory::FastMem::Global().Free(self.overlaps.head, kNodeSize, nullptr);
    self.overlaps.head = nullptr;
}

void Avoidable::Destroy() {
    Lifetime state{this, nullptr, false};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseList, &state);
}

Avoidable* Avoidable::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

void Avoidable::ClearOverlaps() {
    overlaps.ClearDetached(kNodeSize);
}

bool Avoidable::QueryBounds(float* position, float* radius) {
    using Query = bool NFS_THISCALL(void*, float*, float*);
    return (*reinterpret_cast<Query**>(vtable + 4))(this, position, radius);
}

containers::NodeList& AvoidanceSystem::Registry() {
    return AvoidanceRegistryStorage();
}

void AvoidanceSystem::Register(Avoidable* avoidable) {
    Registry().PushBack<OverlapNodes>(&avoidable);
}

void AvoidanceSystem::Unregister(Avoidable* avoidable) {
    auto& list = Registry();
    auto* const sentinel = list.head;
    auto* node = static_cast<containers::RingLinks*>(sentinel->next);
    if (node != sentinel) {
        for (;;) {
            if (Value(node) == avoidable) {
                if (node != sentinel) RemoveNode(list, node);
                break;
            }
            node = static_cast<containers::RingLinks*>(node->next);
            if (node == sentinel) break;
        }
    }
}

void AvoidanceSystem::RecordOverlap(Avoidable* first, Avoidable* second) {
    void* const firstArgument = first;
    void* const secondArgument = second;
    RecordOverlapArguments(firstArgument, secondArgument);
}

void AvoidanceSystem::RecordOverlapArguments(void* const& firstArgument,
                                            void* const& secondArgument) {
    auto* const second = static_cast<Avoidable*>(
        static_cast<void* const volatile&>(secondArgument));
    auto* const first = static_cast<Avoidable*>(
        static_cast<void* const volatile&>(firstArgument));
    auto& list = first->overlaps;
    auto* const sentinel = list.head;
    auto* const node = containers::NodeList::CreateValueNode(
        sentinel, sentinel->previous, &second);
    list.AddSize(1);
    // Native 0x0043A7C2 reloads the first physical argument before linking.
    void* const firstValue = static_cast<void* const volatile&>(firstArgument);
    sentinel->previous = node;
    static_cast<containers::RingLinks*>(node->links.previous)->next = node;
    second->overlaps.PushBack<OverlapNodes>(&firstValue);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00431940, nfs::ai::ConstructAvoidanceRegistry);
NFS_DIAGNOSTIC_CODE(0x00431940, nfs::ai::ConstructAvoidanceRegistry);
NFS_BIND_CODE(0x00883dc0, nfs::ai::InitializeAvoidanceRegistry);
NFS_DIAGNOSTIC_CODE(0x00883dc0, nfs::ai::InitializeAvoidanceRegistry);
