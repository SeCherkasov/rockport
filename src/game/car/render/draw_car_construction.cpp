#include "game/containers/ordered_tree_sentinels.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/render/draw_car_factories.h"
#include "game/car/render/draw_car_construction.h"
#include "game/car/render/draw_car_render_service.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/nodetraits.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void* NFS_THISCALL Construct_68c2e0(void*, const char*, unsigned, unsigned,
                                   unsigned, unsigned, unsigned);
}

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// The head's +14/+15 bytes are tree color/sentinel markers, not part keys.
struct __attribute__((may_alias)) HiddenPartHead {
    HiddenPartHead* volatile left;
    HiddenPartHead* volatile parent;
    HiddenPartHead* volatile right;
    unsigned char unk_0c[9];
    volatile unsigned char sentinel;
    unsigned char unk_16[2];
};
struct alignas(4) ServiceDescriptor {
    unsigned table;
    unsigned nameHash;
    unsigned controller;
    unsigned kind;
    unsigned renderData;
    unsigned collectionKey;
    unsigned char flag;
    unsigned char unk_19[3];
};
static_assert(offsetof(HiddenPartHead, sentinel) == 0x15);
static_assert(sizeof(HiddenPartHead) == 0x18);
static_assert(offsetof(ServiceDescriptor, kind) == 0xc);
static_assert(offsetof(ServiceDescriptor, flag) == 0x18);
static_assert(sizeof(ServiceDescriptor) == 0x1c);

enum class BuildCredit : int { None = -1, Base, HiddenParts, Descriptor };

void InstallClassTables(void* owner, unsigned primary, unsigned behavior,
                        unsigned ownerFace, unsigned model, unsigned children) {
    At<volatile unsigned>(owner, 0) = primary;
    At<volatile unsigned>(owner, 8) = behavior;
    At<volatile unsigned>(owner, 0x4c) = ownerFace;
    At<volatile unsigned>(owner, 0x54) = model;
    At<volatile unsigned>(owner, 0x60) = children;
}
}  // namespace

struct DrawCarBuild {
    DrawCarRenderService* owner;
    void* parameters;
    volatile unsigned* incomingKind;
    volatile BuildCredit credit = BuildCredit::None;
    ServiceDescriptor descriptor;
};

void DrawCarConstruction::InstallServiceTables(DrawCarBuild& build) {
    InstallClassTables(build.owner, NFS_AT(rdata_008AD798, 0xa4),
        NFS_AT(rdata_008AD798, 0x9c), NFS_AT(rdata_008AD798, 0x80),
        NFS_AT(rdata_008AD798), NFS_AT(rdata_008AD778));
    build.owner->service = nullptr;
}
void DrawCarConstruction::InitializeHiddenParts(DrawCarBuild& build) {
    auto& tree = build.owner->hiddenParts;
    tree.head = static_cast<DrawCarPartNode*>(::nfs::containers::AllocateSentinel_6a63a0());
    reinterpret_cast<HiddenPartHead*>(tree.head)->sentinel = 1;
    auto* head = reinterpret_cast<HiddenPartHead*>(tree.head);
    head->parent = head;
    head = reinterpret_cast<HiddenPartHead*>(tree.head);
    head->left = head;
    head = reinterpret_cast<HiddenPartHead*>(tree.head);
    head->right = head;
    tree.count = 0;
}
void DrawCarConstruction::BindInterfaces(DrawCarBuild& build) {
    auto* const owner = build.owner;
    // Native holds this first registry owner before the three reset stores.
    void* const firstBody = Held(owner->body);
    build.credit = BuildCredit::HiddenParts;
    owner->packetVisible = 0;
    owner->distanceBits = 0;
    owner->forceHidden = 0;
    owner->motion = stl::SortedFindValue8(At<void*>(firstBody, 4), CodeAddress(0x4040e0u));
    const auto find = [owner](unsigned key) {
        return stl::SortedFindValue8(At<void*>(owner->body, 4), CodeAddress(key));
    };
    owner->wheels = find(0x404040u);
    owner->engine = find(0x405000u);
    owner->sound = find(0x68cc70u);
    owner->lights = find(0x620fd0u);
    owner->state = find(0x4039e0u);
    owner->extra = find(0x445650u);
}
void DrawCarConstruction::PublishService(DrawCarBuild& build) {
    using Query = void* NFS_THISCALL(void*);
    using QueryWord = unsigned NFS_THISCALL(void*);
    auto* const owner = build.owner;
    if (!owner->wheels) return;
    void* const model = owner->visibility;
    void* const answer = Slot<Query>(model, 0x48)(model);
    const char* name = At<const char*>(At<void*>(answer, 8), 0x1c);
    if (!name) name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    name = Held(name);
    void* const render = Held(owner->visibility);
    void* const host = Held(owner->body);
    const unsigned flag = Slot<QueryWord>(render, 0x40)(render);
    void* const instance = Slot<Query>(host, 0x44)(host);
    const unsigned collection = attrib::HandleGetCollectionKey(
        static_cast<attrib::CollectionHandle*>(instance));
    void* const renderData = Slot<Query>(render, 0xc8)(render);
    // This native formal is read after +C8 but before the +70 callback.
    const unsigned kind = Held(*build.incomingKind);
    void* const controller = Slot<Query>(host, 0x70)(host);
    Construct_68c2e0(&build.descriptor, name, reinterpret_cast<unsigned>(controller),
        kind, reinterpret_cast<unsigned>(renderData), collection, flag);
    build.credit = BuildCredit::Descriptor;
    owner->service = reinterpret_cast<sim::SimObject*>(owner)->PostService(
        0x804c146eu, &build.descriptor);
}
void DrawCarConstruction::Build(void* payload) {
    auto& build = *static_cast<DrawCarBuild*>(payload);
    DrawVehicleResources::Initialize(build.owner, build.parameters);
    build.credit = BuildCredit::Base;
    InstallServiceTables(build);
    InitializeHiddenParts(build);
    BindInterfaces(build);
    PublishService(build);
    // Native drops the unwind frame without destructing its local descriptor.
    build.credit = BuildCredit::None;
}
void DrawCarConstruction::ReleaseOne(void* payload) {
    auto& build = *static_cast<DrawCarBuild*>(payload);
    const BuildCredit credit = build.credit;
    build.credit = static_cast<BuildCredit>(static_cast<int>(credit) - 1);
    switch (credit) {
    case BuildCredit::Descriptor:
        ::nfs::sim::PacketDispatch::RestoreBaseTable(build.descriptor.table);
        break;
    case BuildCredit::HiddenParts:
        stl::Tidy<stl::Node18>(reinterpret_cast<stl::TreeOf<stl::Node18>*>(
            &build.owner->hiddenParts));
        break;
    case BuildCredit::Base:
        DrawVehicleResources::Destroy(build.owner);
        break;
    case BuildCredit::None:
        break;
    }
}
void DrawCarConstruction::ReleaseRemaining(void* payload) {
    auto& build = *static_cast<DrawCarBuild*>(payload);
    if (build.credit == BuildCredit::None) return;
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
void* DrawCarConstruction::InitializeIncoming(void* storage, void* parameters,
                                            volatile unsigned& kind) {
    DrawCarBuild build{static_cast<DrawCarRenderService*>(Held(storage)),
                       Held(parameters), &kind};
    platform::RunWithRuntimeCleanup(Build, ReleaseRemaining, &build);
    return build.owner;
}
__attribute__((noipa,used)) static void* BuildIncoming(void* storage, void* parameters,
                                                     volatile unsigned* kind) {
    return DrawCarConstruction::InitializeIncoming(storage, parameters, *kind);
}
__attribute__((naked)) void* NFS_THISCALL DrawCarConstruction::Initialize(void*, void*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 12(%%ebp),%%eax; pushl %%eax; pushl 8(%%ebp); pushl %%ecx;"
        "call %P[build]; addl $12,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $8"
        : : [build] "i"(&BuildIncoming) : "memory");
}
void* NFS_THISCALL DrawCarConstruction::InitializeTraffic(void* storage, void* parameters) {
    void* const owner = Held(storage);
    Initialize(owner, parameters, 4);
    InstallClassTables(owner, NFS_AT(rdata_008AD798, 0x194),
        NFS_AT(rdata_008AD798, 0x18c), NFS_AT(rdata_008AD798, 0x170),
        NFS_AT(rdata_008AD798, 0xf0), NFS_AT(rdata_008AD798, 0xd4));
    return owner;
}
void* NFS_THISCALL DrawCarConstruction::InitializeKind6(void* storage, void* parameters) {
    void* const owner = Held(storage);
    DrawPerformanceCarConstruction::Initialize(owner, parameters, 6u);
    InstallClassTables(owner, NFS_AT(rdata_008AD798, 0x374),
        NFS_AT(rdata_008AD798, 0x36c), NFS_AT(rdata_008AD798, 0x350),
        NFS_AT(rdata_008AD798, 0x2d0), NFS_AT(rdata_008AD798, 0x2b4));
    return owner;
}
void* NFS_THISCALL DrawCarConstruction::InitializeKind3(void* storage, void* parameters) {
    void* const owner = Held(storage);
    DrawPerformanceCarConstruction::Initialize(owner, parameters, 3u);
    InstallClassTables(owner, NFS_AT(rdata_008AD798, 0x464),
        NFS_AT(rdata_008AD798, 0x45c), NFS_AT(rdata_008AD798, 0x440),
        NFS_AT(rdata_008AD798, 0x3c0), NFS_AT(rdata_008AD798, 0x3a4));
    return owner;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006bbc70, nfs::car::DrawCarConstruction::Initialize);
NFS_DIAGNOSTIC_CODE(0x006bbc70, nfs::car::DrawCarConstruction::Initialize);
NFS_BIND_CODE(0x006bbe70, nfs::car::DrawCarConstruction::InitializeTraffic);
NFS_DIAGNOSTIC_CODE(0x006bbe70, nfs::car::DrawCarConstruction::InitializeTraffic);
NFS_BIND_CODE(0x006bc040, nfs::car::DrawCarConstruction::InitializeKind6);
NFS_DIAGNOSTIC_CODE(0x006bc040, nfs::car::DrawCarConstruction::InitializeKind6);
NFS_BIND_CODE(0x006bc100, nfs::car::DrawCarConstruction::InitializeKind3);
NFS_DIAGNOSTIC_CODE(0x006bc100, nfs::car::DrawCarConstruction::InitializeKind3);
