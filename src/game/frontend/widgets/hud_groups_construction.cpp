#include "game/net/sessions/online_manager_storage.h"
#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/frontend/widgets/countdown.h"
#include "game/frontend/screens/menuzonetrigger.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/frontend/widgets/milestone_board.h"
#include "game/frontend/widgets/leader_board.h"
#include "game/frontend/widgets/race_information.h"
#include "game/frontend/widgets/speedometer_group.h"
#include "game/frontend/legacy/minimap.h"
#include "game/message/queues/actionqueue.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void MarkSubtree(void* node);
void* NFS_THISCALL ConstructCtsGroupPanel_59d0c0(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL ConstructGaugeCluster_59e9d0(void* self, void* registry, const char* screen, void*);
void* NFS_THISCALL ConstructInfractionPanel_5a1380(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL ConstructRadarPanel_59cc30(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL ConstructShiftLightPanel_5a0c60(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL ConstructSpeedbreakerMeter_59e420(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL Construct_59cec0(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL Construct_59d2a0(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL Construct_59dee0(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL Construct_59fc80(void* self, void* owner, const char* screen, void* unused);
void* NFS_THISCALL Construct_5a0ef0(void* self, void* container, const char* screen, void*);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
void* NFS_THISCALL Construct_5d8660(void* self, unsigned count);
}  // namespace nfs::race
namespace nfs::sweep52 {
void Apply_5248c0(const char* name, unsigned flag);
}  // namespace nfs::sweep52



namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(void* base, unsigned offset) { return static_cast<unsigned char*>(base) + offset; }
const char* Text(unsigned value) { return reinterpret_cast<const char*>(value); }
using GroupConstructor = void* NFS_THISCALL(void*, void*, const char*, void*);
// Keeping this out of line retains the native zero-this mask before the base.
void* __attribute__((noipa)) BoundRegistry(void* storage, void* registry) {
    return storage != nullptr ? registry : nullptr;
}
}
struct FEngHud::Construction {
    FEngHud* self;
    volatile unsigned* incoming;
    void* registry;
    void* extra;
    int initialKind;
    const char* initialScreen;
    volatile ConstructionStage stage;
    const char* Screen() const { return Text(incoming[1]); }
};
void FEngHud::InitializeInfrastructure(Construction& work) {
    race::Construct_5d8660(work.registry, 0x14u);
    work.stage = ConstructionStage::Registry;
    CodeAt<void* NFS_THISCALL(void*, void*)>(0x0059ca00u)(
        this, BoundRegistry(this, work.registry));
    const unsigned kind = work.incoming[0];
    work.extra = reinterpret_cast<void*>(work.incoming[3]);
    work.stage = ConstructionStage::BoundBase;
    At<Word>(this, 0) = NFS_AT(rdata_008A2538);
    static_cast<volatile FEngHud*>(this)->kind = static_cast<int>(kind);
    static_cast<volatile FEngHud*>(this)->context = work.extra;
    message::ActionQueue::Construct(Offset(this, 0x30), 1u);
    work.initialKind = static_cast<volatile FEngHud*>(this)->kind;
    void* const owner = reinterpret_cast<void*>(work.incoming[2]);
    work.initialScreen = work.Screen();
    work.stage = ConstructionStage::ActionQueue;
    static_cast<volatile FEngHud*>(this)->stateByte = 0;
    static_cast<volatile FEngHud*>(this)->hasTurbo = 0;
    // +2F4 and all padding remain untouched.
    constexpr WidgetSlot fields[] = {
        &FEngHud::speedometer, &FEngHud::gaugeCluster, &FEngHud::field_2c8,
        &FEngHud::shiftLight, &FEngHud::ctsPanel, &FEngHud::field_2d4,
        &FEngHud::field_2d8, &FEngHud::field_2dc, &FEngHud::field_2e0,
        &FEngHud::field_2e4, &FEngHud::speedbreaker, &FEngHud::field_2ec,
        &FEngHud::field_2f0, &FEngHud::raceInformation, &FEngHud::leaderBoard,
        &FEngHud::field_300, &FEngHud::milestoneBoard, &FEngHud::field_308,
        &FEngHud::field_30c, &FEngHud::field_310, &FEngHud::pendingNotice,
        &FEngHud::field_318, &FEngHud::radar, &FEngHud::minimap,
        &FEngHud::field_324, &FEngHud::eventIcons, &FEngHud::infractions,
    };
    for (WidgetSlot slot : fields) (static_cast<volatile FEngHud*>(this)->*slot) = nullptr;
    At<unsigned char>(this, 0x330) = 0;
    static_cast<volatile FEngHud*>(this)->owner = owner;
    static_cast<volatile FEngHud*>(this)->screen = work.initialScreen;
}
void FEngHud::InitializeScreen(Construction& work) {
    if (work.initialKind != 4 && work.initialKind != 6) {
        HudResourceManager::Shared().Begin(work.initialKind, const_cast<char*>(work.initialScreen));
    }
    const char* const forwardScreen = work.Screen();
    ScreenPackageStack::Current()->PushUncontrolledPackage(forwardScreen, 0x66);
    sweep52::Apply_5248c0(work.Screen(), 0);
}
void* FEngHud::AllocateWidget(Construction& work, unsigned bytes, ConstructionStage stage) {
    void* const block = memory::runtime::Allocate(bytes);
    // Native [ESP+24] is the original writable S4, not a private local.
    work.incoming[0] = reinterpret_cast<unsigned>(block);
    work.stage = stage;
    return block;
}
void FEngHud::PublishWidget(Construction& work, WidgetSlot slot, void* widget) {
    work.stage = ConstructionStage::ActionQueue;
    (static_cast<volatile FEngHud*>(this)->*slot) = widget;
}
void FEngHud::ConstructCommonWidgets(Construction& work) {
    void* block;
    void* widget;
    block = AllocateWidget(work, 0x50u, ConstructionStage::Speedometer);
    widget = block == nullptr ? nullptr : static_cast<SpeedometerGroup*>(block)->Initialize(work.registry, static_cast<volatile FEngHud*>(this)->screen);
    PublishWidget(work, &FEngHud::speedometer, widget);
    block = AllocateWidget(work, 0x80u, ConstructionStage::RaceInformation);
    widget = block == nullptr ? nullptr : RaceInformation::InitializeAt(block, work.registry, work.Screen());
    PublishWidget(work, &FEngHud::raceInformation, widget);
    block = AllocateWidget(work, 0x278u, ConstructionStage::LeaderBoard);
    widget = block == nullptr ? nullptr : LeaderBoard::InitializeAt(block, work.registry, work.Screen());
    PublishWidget(work, &FEngHud::leaderBoard, widget);
    block = AllocateWidget(work, 0x48u, ConstructionStage::Group_59e260);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x0059e260u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2e4, widget);
    block = AllocateWidget(work, 0x40u, ConstructionStage::Group_59e0f0);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x0059e0f0u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2ec, widget);
    block = AllocateWidget(work, 0x98u, ConstructionStage::Group_59dee0);
    widget = block == nullptr ? nullptr : Construct_59dee0(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2f0, widget);
    block = AllocateWidget(work, 0x50u, ConstructionStage::Group_5a0380);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x005a0380u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2dc, widget);
    block = AllocateWidget(work, 0x48u, ConstructionStage::Group_59ec70);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x0059ec70u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_310, widget);
    block = AllocateWidget(work, 0x50u, ConstructionStage::Group_59dd30);
    widget = block == nullptr ? nullptr : static_cast<Countdown*>(block)->Initialize(work.registry, work.Screen());
    static_cast<volatile FEngHud*>(this)->field_318 = widget;
}
void FEngHud::ConstructAlternateWidgets(Construction& work) {
    void* block;
    void* widget;
    block = AllocateWidget(work, 0x48u, ConstructionStage::Group_59e620);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x0059e620u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2e0, widget);
    block = AllocateWidget(work, 0x70u, ConstructionStage::Group_5a0ef0);
    widget = block == nullptr ? nullptr : Construct_5a0ef0(block, work.registry, static_cast<volatile FEngHud*>(this)->screen, work.extra);
    PublishWidget(work, &FEngHud::field_2c8, widget);
    block = AllocateWidget(work, 0x68u, ConstructionStage::ShiftLight);
    widget = block == nullptr ? nullptr : ConstructShiftLightPanel_5a0c60(block, work.registry, static_cast<volatile FEngHud*>(this)->screen, work.extra);
    static_cast<volatile FEngHud*>(this)->shiftLight = widget;
    work.stage = ConstructionStage::ActionQueue;
}
void FEngHud::ConstructPursuitWidgets(Construction& work) {
    void* block;
    void* widget;
    void* const world = *reinterpret_cast<Pointer volatile*>(::nfs::race::PublishedRaceStatus::Address());
    if (world != nullptr && At<SignedWord>(world, 0x1964) == 2) {
        block = AllocateWidget(work, 0x50u, ConstructionStage::Group_59d2a0);
        widget = block == nullptr ? nullptr : Construct_59d2a0(block, work.registry, work.Screen(), work.extra);
        PublishWidget(work, &FEngHud::field_2d4, widget);
    }
    block = AllocateWidget(work, 0x58u, ConstructionStage::Group_59cec0);
    widget = block == nullptr ? nullptr : Construct_59cec0(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_2d8, widget);
    block = AllocateWidget(work, 0x50u, ConstructionStage::CtsPanel);
    widget = block == nullptr ? nullptr : ConstructCtsGroupPanel_59d0c0(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::ctsPanel, widget);
    block = AllocateWidget(work, 0xd8u, ConstructionStage::Group_59fc80);
    widget = block == nullptr ? nullptr : Construct_59fc80(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_300, widget);
    block = AllocateWidget(work, 0xe8u, ConstructionStage::Milestones);
    widget = block == nullptr ? nullptr : MilestoneBoard::InitializeAt(block, work.registry, work.Screen());
    PublishWidget(work, &FEngHud::milestoneBoard, widget);
    block = AllocateWidget(work, 0x58u, ConstructionStage::Group_5a01d0);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x005a01d0u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_308, widget);
    block = AllocateWidget(work, 0x58u, ConstructionStage::EventIcons);
    widget = block == nullptr ? nullptr : MenuZoneTrigger::Construct(static_cast<MenuZoneTrigger*>(block), work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::eventIcons, widget);
    block = AllocateWidget(work, 0x50u, ConstructionStage::Infractions);
    widget = block == nullptr ? nullptr : ConstructInfractionPanel_5a1380(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::infractions, widget);
    block = AllocateWidget(work, 0x70u, ConstructionStage::Radar);
    widget = block == nullptr ? nullptr : ConstructRadarPanel_59cc30(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::radar, widget);
}
void FEngHud::ConstructRaceWidgets(Construction& work) {
    void* block;
    void* widget;
    block = AllocateWidget(work, 0x50u, ConstructionStage::Group_5a0060);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x005a0060u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_30c, widget);
    block = AllocateWidget(work, 0x78u, ConstructionStage::GaugeCluster);
    widget = block == nullptr ? nullptr : ConstructGaugeCluster_59e9d0(block, work.registry, static_cast<volatile FEngHud*>(this)->screen, work.extra);
    static_cast<volatile FEngHud*>(this)->gaugeCluster = widget;
    // Both the field store and next kind read still carry the allocation credit.
    const bool pursuit = static_cast<volatile FEngHud*>(this)->kind == 1;
    work.stage = ConstructionStage::ActionQueue;
    if (pursuit) ConstructPursuitWidgets(work);
    const int kind = static_cast<volatile FEngHud*>(this)->kind;
    if (kind == 1 || kind == 3) {
        block = AllocateWidget(work, 0x338u, ConstructionStage::Minimap);
        widget = block == nullptr ? nullptr : Minimap::InitializeArtAt(block, work.Screen());
        static_cast<volatile FEngHud*>(this)->minimap = widget;
        work.stage = ConstructionStage::ActionQueue;
    }
}
void FEngHud::ConstructBoostWidgets(Construction& work) {
    const int kind = static_cast<volatile FEngHud*>(this)->kind;
    if (kind != 1 && kind != 2) return;
    void* block;
    void* widget;
    block = AllocateWidget(work, 0x58u, ConstructionStage::Speedbreaker);
    widget = block == nullptr ? nullptr : ConstructSpeedbreakerMeter_59e420(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::speedbreaker, widget);
    block = AllocateWidget(work, 0x48u, ConstructionStage::Group_59ca80);
    widget = block == nullptr ? nullptr : CodeAt<GroupConstructor>(0x0059ca80u)(block, work.registry, work.Screen(), work.extra);
    PublishWidget(work, &FEngHud::field_324, widget);
}
void FEngHud::BindPendingNotice(Construction& work) {
    // The native gate publishes AL only. This final raw record has no allocation credit.
    const unsigned char pending = static_cast<unsigned char>(race::Pending_735620(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))));
    if (pending != 0) {
        void* const record = memory::runtime::Allocate(0x38u);
        if (record != nullptr) {
            void* const head = Offset(record, 8);
            At<Pointer>(head, 0) = head;
            At<Pointer>(head, 4) = head;
            const char* const screen = work.Screen();
            At<Pointer>(record, 0x10) = const_cast<char*>(screen);
            At<Word>(record, 0x18) = 0x20;
            At<Word>(record, 0x1c) = 0;
            At<Word>(record, 0x20) = 0;
            At<Word>(record, 0x24) = 0;
            At<unsigned char>(record, 0x28) = 0;
            At<Word>(record, 0) = NFS_AT(rdata_008A1F2C, 0x54);
            At<Word>(record, 0x34) = 0;
            At<Pointer>(record, 0x30) = const_cast<char*>(screen);
        }
        static_cast<volatile FEngHud*>(this)->pendingNotice = record;
    } else {
        const char* const screen = work.Screen();
        MarkSubtree(SelectNodeOfKind2_5251e0(screen, reinterpret_cast<const void*>(0xc18c12fdu)));
        MarkSubtree(SelectNodeOfKind2_5251e0(screen, reinterpret_cast<const void*>(0xc18c12feu)));
    }
}
void FEngHud::FinishInitialization() {
    static_cast<volatile FEngHud*>(this)->featureLow = 0;
    static_cast<volatile FEngHud*>(this)->featureHigh = 0;
    SetFeatures(0xffffffffu, 0);
    SetFeatures(0, 0);
    void* const owner = static_cast<volatile FEngHud*>(this)->owner;
    void* const table = At<Pointer>(owner, 0);
    using OwnerValue = void* NFS_THISCALL(void*);
    auto* const read = *reinterpret_cast<OwnerValue* volatile*>(
        reinterpret_cast<unsigned>(table) + 0x34u);
    void* const value = read(owner);
    auto* const queue = static_cast<message::ActionQueue*>(Offset(this, 0x30));
    if (!queue->IsEnabled()) {
        CodeAt<void NFS_THISCALL(void*, void*)>(0x00648140u)(queue, value);
        queue->SetEnabled(1);
        queue->Reset();
    }
}
void FEngHud::ConstructHud(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    FEngHud* const self = work.self;
    self->InitializeInfrastructure(work);
    self->InitializeScreen(work);
    self->ConstructCommonWidgets(work);
    const int kind = static_cast<volatile FEngHud*>(self)->kind;
    work.stage = ConstructionStage::ActionQueue;
    if (kind == 2 || kind == 5 || kind == 6) self->ConstructAlternateWidgets(work);
    else self->ConstructRaceWidgets(work);
    self->ConstructBoostWidgets(work);
    self->BindPendingNotice(work);
    self->FinishInitialization();
    work.stage = ConstructionStage::None;
}
void FEngHud::ReleaseConstructionStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const ConstructionStage stage = work.stage;
    const int value = static_cast<int>(stage);
    // Native map: allocation states3..28 return to queue2; queue→base→registry→−1.
    work.stage = value >= 3 ? ConstructionStage::ActionQueue
                           : static_cast<ConstructionStage>(value - 1);
    if (stage == ConstructionStage::Registry) {
        stl::ReleaseFastEightByteVectorStorage(work.registry);
    } else if (stage == ConstructionStage::BoundBase) {
        CodeAt<void NFS_THISCALL(void*)>(0x0059c9d0u)(work.self);
    } else if (stage == ConstructionStage::ActionQueue) {
        static_cast<message::ActionQueue*>(Offset(work.self, 0x30))->Destroy();
    } else {
        const unsigned tags[] = {
            NFS_AT(rdata_008A2994),
            NFS_AT(rdata_008A2980),
            NFS_AT(rdata_008A2970),
            NFS_AT(rdata_008A295C),
            NFS_AT(rdata_008A2948),
            NFS_AT(rdata_008A2934),
            NFS_AT(rdata_008A2924),
            NFS_AT(rdata_008A2914),
            NFS_AT(rdata_008A2904),
            NFS_AT(rdata_008A2820),
            NFS_AT(rdata_008A280C),
            NFS_AT(rdata_008A27F8),
            NFS_AT(rdata_008A28F0),
            NFS_AT(rdata_008A28E0),
            NFS_AT(rdata_008A28D0),
            NFS_AT(rdata_008A28C0),
            NFS_AT(rdata_008A28B0),
            NFS_AT(rdata_008A289C),
            NFS_AT(rdata_008A2888),
            NFS_AT(rdata_008A2878),
            NFS_AT(rdata_008A2864),
            NFS_AT(rdata_008A2854),
            NFS_AT(rdata_008A2840),
            NFS_AT(rdata_008A2834),
            NFS_AT(rdata_008A27E0),
            NFS_AT(rdata_008A27CC),
        };
        const unsigned tag = tags[value - 3];
        // The action reloads original S4 after decrementing the native credit.
        void* const block = reinterpret_cast<void*>(work.incoming[0]);
        CodeAt<void(void*, const char*, unsigned)>(0x00652b40u)(block, Text(tag), 0);
    }
}
void FEngHud::UnwindConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    while (work.stage != ConstructionStage::None) {
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
    }
}
FEngHud* FEngHud::InitializeBorrowed(volatile unsigned* incoming) {
    Construction work{this, incoming, Offset(this, 8), nullptr, 0, nullptr, ConstructionStage::None};
    platform::RunWithRuntimeCleanup(ConstructHud, UnwindConstruction, &work);
    return this;
}
FEngHud* FEngHud::Initialize(unsigned kind, const char* screen,
                              void* owner, unsigned extra) {
    volatile unsigned incoming[4] = {kind, reinterpret_cast<unsigned>(screen),
                                   reinterpret_cast<unsigned>(owner), extra};
    return InitializeBorrowed(incoming);
}

FEngHud* __attribute__((noipa, force_align_arg_pointer))
FEngHud::InitializeBody(FEngHud* self, volatile unsigned* incoming) { return self->InitializeBorrowed(incoming); }
// Borrow all four actual cells. S4 changes from kind to each current allocation;
// S8 and S12 are read at their native points; S16 is held after the base call.
FEngHud* NFS_THISCALL __attribute__((naked, noipa))
FEngHud::InitializeStorage(FEngHud*, unsigned, const char*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 : : "i"(&FEngHud::InitializeBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a6600, nfs::frontend::FEngHud::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005a6600, nfs::frontend::FEngHud::InitializeStorage);
