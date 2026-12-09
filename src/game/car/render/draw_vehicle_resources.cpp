#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/attrib/behavior_component.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL ElementFree_6b8db0(void*); }

namespace nfs::car {
namespace {
template <class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template <class T> T& At(void* storage, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(storage) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
void InitializeChildHolder(DrawVehicleChildHolder* holder, void* owner) {
    holder->table = NFS_AT(attachmentObserverBaseDispatch);
    holder->children.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode)));
    holder->children.size = 0;
    holder->owner = owner;
}
}  // namespace

struct DrawVehicleBuild {
    DrawVehicleResources* owner;
    void* parameters;
    DrawVehicleChildHolder* allocation = nullptr;
    volatile int credit = -1;
};
struct DrawVehicleHolderBuild {
    void* model;
    DrawVehicleChildHolder* allocation = nullptr;
    volatile bool ownsAllocation = false;
};

void DrawVehicleResources::RegisterInterfaces(DrawVehicleBuild& build) {
    auto* const owner = static_cast<unsigned char*>(At<void*>(build.parameters, 4));
    build.credit = 0;
    void* const registry = owner ? owner + 0x10 : nullptr;
    ownerInterface.table = NFS_AT(sharedUnitAndBaseInterface,
        __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ownerInterface.registry = registry;
    stl::SortedInsert8(registry, CodeAddress(0x00404ff0u), &ownerInterface);
    ownerInterface.table = NFS_AT(vehicleDrawOwnerRegistrationDispatch);
    build.credit = 1;

    void* const selfRegistry = reinterpret_cast<unsigned>(build.owner) != 0
        ? reinterpret_cast<unsigned char*>(build.owner) + 0x10 : nullptr;
    IModel::Initialize(&model, static_cast<sim::InterfaceRegistry*>(selfRegistry));
    build.credit = 2;
    childInterface.table = NFS_AT(sharedUnitAndBaseInterface,
        __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    childInterface.registry = selfRegistry;
    stl::SortedInsert8(selfRegistry, CodeAddress(0x00402820u), &childInterface);
    childInterface.table = NFS_AT(registeredInterfaceBaseDispatch);
    model.table = NFS_AT(rdata_008AD488);
    build.credit = 3;
}

void DrawVehicleResources::PublishTables() {
    objectTable = NFS_AT(rdata_008AD488, 0xa4);
    behaviorTable = NFS_AT(rdata_008AD488, 0x9c);
    ownerInterface.table = NFS_AT(rdata_008AD488, 0x80);
    childInterface.table = NFS_AT(rdata_008AD230, 0x238);
    renderer = nullptr;
}

void DrawVehicleResources::InitializeOwnedLists(DrawVehicleBuild& build) {
    build.allocation = static_cast<DrawVehicleChildHolder*>(
        memory::FastMemAlloc(memory::kFastMem, sizeof(DrawVehicleChildHolder), nullptr));
    build.credit = 4;
    if (build.allocation) InitializeChildHolder(build.allocation, &childInterface);
    // Native state4 only frees the raw holder while its list is being built.
    build.credit = 3;
    childModels = build.allocation;
    parts.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode)));
    parts.size = 0;
    causality = 0;
    causalityTimeBits = 0;
    build.credit = 5;
}

void DrawVehicleResources::ResolveRenderer() {
    using Query = void* NFS_THISCALL(void*);
    void* const found = stl::SortedFindValue8(At<void*>(body, 4), CodeAddress(0x00620c50u));
    if (found) renderer = Slot<Query>(found, 4)(found);
}

void DrawVehicleResources::Build(void* payload) {
    auto& build = *static_cast<DrawVehicleBuild*>(payload);
    ::nfs::attrib::BehaviorComponent::ConstructEntry(build.owner, build.parameters, reinterpret_cast<void*>(2u));
    build.owner->RegisterInterfaces(build);
    build.owner->PublishTables();
    build.owner->InitializeOwnedLists(build);
    build.owner->ResolveRenderer();
    build.credit = -1;
}
void DrawVehicleResources::ReleaseOne(void* payload) {
    auto& build = *static_cast<DrawVehicleBuild*>(payload);
    const int credit = build.credit;
    build.credit = credit >= 4 ? 3 : credit - 1;
    switch (credit) {
    case 5: stl::ElementFree_6b8db0(&build.owner->parts); break;
    case 4: memory::FastMem::ReleaseBlock(build.allocation, sizeof(DrawVehicleChildHolder)); break;
    case 3: sim::RegisteredInterface::ReleaseStorage(&build.owner->childInterface); break;
    case 2: IModel::ReleaseStorage(&build.owner->model); break;
    case 1: sim::RegisteredInterface::ReleaseStorage(&build.owner->ownerInterface); break;
    case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(build.owner); break;
    }
}
void DrawVehicleResources::ReleaseRemaining(void* payload) {
    auto& build = *static_cast<DrawVehicleBuild*>(payload);
    if (build.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
void* NFS_THISCALL DrawVehicleResources::Initialize(void* storage, void* parameters) {
    DrawVehicleBuild build{static_cast<DrawVehicleResources*>(Held(storage)), Held(parameters)};
    platform::RunWithRuntimeCleanup(Build, ReleaseRemaining, &build);
    return build.owner;
}

void DrawVehicleResources::BuildHolder(void* payload) {
    auto& build = *static_cast<DrawVehicleHolderBuild*>(payload);
    using Delete = void NFS_THISCALL(void*, unsigned);
    void* const old = At<void* volatile>(build.model, 0x18);
    if (old) Slot<Delete>(old, 0)(old, 1);
    build.allocation = static_cast<DrawVehicleChildHolder*>(
        memory::FastMemAlloc(memory::kFastMem, sizeof(DrawVehicleChildHolder), nullptr));
    build.ownsAllocation = true;
    if (build.allocation) {
        void* const registry = reinterpret_cast<unsigned>(build.model) != 0x54u
            ? static_cast<unsigned char*>(build.model) + 0xc : nullptr;
        InitializeChildHolder(build.allocation, registry);
    }
    At<DrawVehicleChildHolder* volatile>(build.model, 0x18) = build.allocation;
    build.ownsAllocation = false;
}
void DrawVehicleResources::ReleaseHolder(void* payload) {
    auto& build = *static_cast<DrawVehicleHolderBuild*>(payload);
    if (build.ownsAllocation) {
        build.ownsAllocation = false;
        memory::FastMem::ReleaseBlock(build.allocation, sizeof(DrawVehicleChildHolder));
    }
}
void NFS_THISCALL DrawVehicleResources::ResetChildModels(void* model) {
    DrawVehicleHolderBuild build{Held(model)};
    platform::RunWithRuntimeCleanup(BuildHolder, ReleaseHolder, &build);
}

void DrawVehicleResources::StopEffects() {
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const owner = Held(this);
    auto* const initialHead = owner->effectsHead;
    auto* node = initialHead->next;
    if (node != initialHead) do {
        void* const effect = node->effect;
        if (effect) Slot<Delete>(effect, 0)(effect, 1);
        node = node->next;
    } while (node != owner->effectsHead);
    node = owner->effectsHead->next;
    auto* head = owner->effectsHead;
    head->next = head;
    head = owner->effectsHead;
    head->previous = head;
    auto* const emptyHead = owner->effectsHead;
    owner->effectCount = 0;
    if (node == emptyHead) return;
    do {
        auto* const next = node->next;
        memory::FastMemFree(memory::kFastMem, node, sizeof(DrawVehicleEffectNode), nullptr);
        node = next;
    } while (node != owner->effectsHead);
}
void NFS_THISCALL DrawVehicleResources::StopEffectsEntry(void* storage) {
    static_cast<DrawVehicleResources*>(storage)->StopEffects();
}

void* DrawVehicleResources::VisitChildren(void* model, void* volatile& visitor) {
    using Query = void* NFS_THISCALL(void*);
    using Visit = bool NFS_THISCALL(void*, void*);
    void* const face = static_cast<unsigned char*>(model) + 0xc;
    auto* const list = static_cast<DrawVehicleList*>(Slot<Query>(face, 0x18)(face));
    if (!list) return visitor;
    auto* const initialHead = list->head;
    auto* node = static_cast<DrawVehicleEffectNode*>(initialHead->next);
    if (node == reinterpret_cast<DrawVehicleEffectNode*>(initialHead)) return visitor;
    do {
        void* const object = node->effect;
        void* const child = stl::SortedFindValue8(At<void*>(object, 4), CodeAddress(0x0068b7e0u));
        if (child) {
            void* const mine = reinterpret_cast<unsigned>(model) != 0x54u ? model : nullptr;
            void* const theirs = Slot<Query>(child, 0x58)(child);
            const bool match = theirs ? mine && At<unsigned>(theirs, 4) == At<unsigned>(mine, 4)
                                      : mine == nullptr;
            if (match) {
                void* const currentVisitor = visitor;
                if (!Slot<Visit>(currentVisitor, 0)(currentVisitor, child)) return currentVisitor;
            }
        }
        node = node->next;
    } while (node != reinterpret_cast<DrawVehicleEffectNode*>(
                 list->head));
    return visitor;
}
__attribute__((noipa,used)) static void* VisitIncoming(void* model, void* volatile* visitor) {
    return DrawVehicleResources::VisitChildren(Held(model), *visitor);
}
__attribute__((naked)) void* NFS_THISCALL DrawVehicleResources::VisitChildrenEntry(void*, void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx; call %P[visit];"
        "addl $8,%%esp; leave; .cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [visit] "i"(&VisitIncoming) : "memory");
}
unsigned* NFS_THISCALL DrawVehicleResources::GetName(DrawVehicleResources*, unsigned*) {
    // The provider runs before the native entry fetches its output cell.
    asm volatile("movl %c[source](%%ecx),%%ecx\n\tmovl (%%ecx),%%eax\n\t"
                 "call *0x48(%%eax)\n\tmovl 8(%%eax),%%ecx\n\t"
                 "movl 0x18(%%ecx),%%edx\n\tmovl 4(%%esp),%%eax\n\t"
                 "movl %%edx,(%%eax)\n\tret $4"
        :: [source] "i"(offsetof(DrawVehicleResources, visibility)) : "memory");
}

template <unsigned Offset>
void* NFS_THISCALL DeleteDrawVehicleResourcesFromInterface(void* face, unsigned flags) {
    return DrawVehicleResources::Delete(static_cast<char*>(face) - Offset, flags);
}

unsigned NFS_THISCALL DrawVehicleChildListEntry(const sim::RegisteredInterface* childInterface) {
    static_assert(offsetof(DrawVehicleResources, childModels) - offsetof(DrawVehicleResources, childInterface) == 0xc);
    const auto* vehicle = reinterpret_cast<const DrawVehicleResources*>(
        reinterpret_cast<const unsigned char*>(childInterface) - offsetof(DrawVehicleResources, childInterface));
    return reinterpret_cast<unsigned>(vehicle->childModels) + offsetof(DrawVehicleChildHolder, children);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b9070, nfs::car::DrawVehicleChildListEntry);
NFS_DIAGNOSTIC_CODE(0x006b9070, nfs::car::DrawVehicleChildListEntry);

NFS_BIND_CODE(0x00693940, nfs::car::DrawVehicleResources::GetName);
NFS_DIAGNOSTIC_CODE(0x00693940, nfs::car::DrawVehicleResources::GetName);
NFS_BIND_CODE(0x006b03e0, nfs::car::DrawVehicleResources::VisitChildrenEntry);
NFS_DIAGNOSTIC_CODE(0x006b03e0, nfs::car::DrawVehicleResources::VisitChildrenEntry);
NFS_BIND_CODE(0x006b4560, nfs::car::DrawVehicleResources::StopEffectsEntry);
NFS_DIAGNOSTIC_CODE(0x006b4560, nfs::car::DrawVehicleResources::StopEffectsEntry);
NFS_BIND_CODE(0x006b9e70, nfs::car::DrawVehicleResources::Initialize);
NFS_DIAGNOSTIC_CODE(0x006b9e70, nfs::car::DrawVehicleResources::Initialize);
NFS_BIND_CODE(0x006ba010, nfs::car::DrawVehicleResources::ResetChildModels);
NFS_DIAGNOSTIC_CODE(0x006ba010, nfs::car::DrawVehicleResources::ResetChildModels);

NFS_BIND_CODE(0x006b9080, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006b9080, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x08u>);
NFS_BIND_CODE(0x006b9090, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006b9090, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x4cu>);
NFS_BIND_CODE(0x006b90a0, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x006b90a0, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x54u>);
NFS_BIND_CODE(0x006b90b0, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x60u>);
NFS_DIAGNOSTIC_CODE(0x006b90b0, nfs::car::DeleteDrawVehicleResourcesFromInterface<0x60u>);
