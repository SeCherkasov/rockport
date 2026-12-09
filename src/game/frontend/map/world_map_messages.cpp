#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/map/world_icon_latch.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/cursor_state.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/map/world_map_detail.h"

namespace nfs::ai {
unsigned Handle_425200(unsigned index);
void* ClearField74_41ace0();
}  // namespace nfs::ai
namespace nfs::frontend {
bool GPS_IsEngaged();
bool NFS_THISCALL ClampToBox_51fac0(void* self, float* first, float* second);
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);
void ElementCentre_524ee0(void* element, float* across, float* down);
void ElementFarCorner_515140(void* element, float* across, float* down);
void Latch_51fa10(void* object);
void NFS_THISCALL AddPlayerCar_530f40(void* self);
void NFS_THISCALL EvaluateBounds_552da0(void* self);

void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void* self, unsigned index);
void Release_51fa30();

void* PostLocalisedRecord_598c00(void* first, void* second, void* third, void* fourth, void* fifth, void* sixth, void* seventh, void* eighth, void* tenth, unsigned hash, ...);
void* PostLocalisedText_598a60(void* first, void* second, void* third, void* fourth, void* fifth, unsigned hash, ...);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::sweep18 {
void NFS_THISCALL StepQuality_552cb0(void* self, int step);
}  // namespace nfs::sweep18

namespace nfs::frontend::world_map_detail {
namespace {
struct EventConstruction { void* block; bool armed; };
void ConstructEvent(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    if (state.block != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
        ::nfs::message::QueuedEventHeader::WorldMapOff>(state.block);
    state.armed = false;
}
void ReleaseEvent(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    if (!state.armed) return;
    state.armed = false;
    CodeAt<void(void*, unsigned)>(0x00627420u)(state.block, 8);
}
}
void StartMapEvent() {
    EventConstruction state{memory::BumpAllocate(8), true};
    platform::RunWithRuntimeCleanup(ConstructEvent, ReleaseEvent, &state);
}
} // namespace nfs::frontend::world_map_detail

namespace nfs::frontend {
namespace {
enum class Message : unsigned {
    ZoomOut = 0x5073ef13u,
    RefreshSelection = 0x35f8620bu,
    Accept = 0x0c407210u,
    ZoomAxis = 0x9803f6e2u,
    NextCategory = 0x9120409eu,
    PreviousCategory = 0xb5971bf1u,
    CloseSelection = 0xb5af2461u,
    Back = 0x911ab364u,
    SetGpsTarget = 0xa16ca7bdu,
    TogglePlacement = 0xc519bfc3u,
    SelectionChanged = 0x72619778u,
    RefreshPrompts = 0x911c0a4bu,
    StartEvent = 0xe1fde1d1u,
    ZoomIn = 0xd9feec59u,
    DragIcons = 0xc98356bau,
};

void* Address(unsigned value) {
    return ::nfs::OpaqueAt<void>(value);
}

template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

using StepQualityFn = void NFS_THISCALL(void* self, int step);

using HandleFn = unsigned(unsigned port);

using PostRecordFn = void*(void* first, void* second, void* third,
                           void* fourth, void* fifth, void* sixth,
                           void* seventh, void* eighth, void* tenth,
                           unsigned hash, ...);
using PostTextFn = void*(void* first, void* second, void* third, void* fourth,
                         void* fifth, unsigned hash, ...);

using FindEntryFn = void* NFS_THISCALL(void* self, const void* key);
using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

using TeardownFn = void NFS_THISCALL(void* self);

using SelectIndexFn = void NFS_THISCALL(void* self, unsigned index);


using HeldFn = bool();
using ClearHeldFn = void*();
using ReleaseHeldFn = void();

using AskPointFn = unsigned char(const float* point, int flag);

using LatchFn = void(void* object);

using NameMatchesFn = unsigned char NFS_THISCALL(void* self, const char* name);


using EvaluateFn = void NFS_THISCALL(void* self);

using CornerFn = void(void* element, float* across, float* down);

using ClampFn = bool NFS_THISCALL(void* self, float* first, float* second);


using SlotVoidFn = void NFS_THISCALL(void* self);
using SlotAskFn = unsigned NFS_THISCALL(void* self);
using SlotScreenKeyFn = void NFS_THISCALL(void* self, void* screen,
                                          unsigned key);
using SlotScreenFn = void NFS_THISCALL(void* self, void* screen);
using SlotPairFn = void NFS_THISCALL(void* self, float* pair);
using SlotScalarFn = void NFS_THISCALL(void* self, float value);

void PostPrompt(WorldMapScreen* self) {
    self->PublishPrompts();
}

void NotifyPanel(WorldMapScreen* self) {
    void* const panel = View(self)->menu.selectedItem;
    if (panel == nullptr) {
        return;
    }
    VirtualAt<SlotVoidFn>(panel, 0x28)(panel);
}

void PostDialogLine(WorldMapScreen* self) {
    const unsigned port = ::nfs::Named<HandleFn>(&::nfs::ai::Handle_425200)(1u);
    if (port == 0) {
        return;
    }

    void* const handle = reinterpret_cast<void*>(port);
    if (VirtualAt<SlotAskFn>(handle, 0x4)(handle) == 0) {
        return;
    }

    if (Global<char>(NFS_AT(bss_0091CFB9)) != 0) {
        Global<char>(NFS_AT(bss_0091CFB9)) = 0;
    }

    void* const carried = View(self)->selectedIcon;
    if (carried != nullptr && At<void*>(carried, 0x30) != nullptr) {
        ::nfs::Named<PostRecordFn>(&::nfs::frontend::PostLocalisedRecord_598c00)(
            View(self)->menu.package, Address(NFS_AT(rdata_0089736C)), Address(3u),
            Address(0x70e01038u), Address(0x417b25e4u), Address(0xa16ca7bdu),
            Address(0xb4edeb6du), Address(0xb4edeb6du), Address(1u),
            0x96ac0a32u);
        return;
    }

    if (Global<void*>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot())) == nullptr) {
        return;
    }
    ::nfs::Named<PostRecordFn>(&::nfs::frontend::PostLocalisedRecord_598c00)(
        View(self)->menu.package, Address(NFS_AT(rdata_0089736C)), Address(3u),
        Address(0x417b2601u), Address(0x1a294dadu), Address(0xa16ca7bdu),
        Address(0xb4edeb6du), Address(0xb4edeb6du), Address(1u), 0xa6be2ebbu);
}

void ToggleDialogState(WorldMapScreen* self) {
    if (View(self)->placing != 0) {
        return;
    }
    if (View(self)->category == 3) {
        return;
    }

    void* const owner = View(self)->legendMenu;
    if (owner != nullptr) {
        void* const entry = static_cast<::nfs::frontend::FEObject*>(owner)->FindScript(reinterpret_cast<const void*>(0x7efe8ff4u));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(owner)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0;
        }
    }

    View(self)->selectedIcon = nullptr;
    WorldMapScreen::ReleaseChildren(self);
    ::nfs::Named<TeardownFn>(&::nfs::frontend::AddPlayerCar_530f40)(self);

    const int state = View(self)->category;
    if (state == 0) {
        View(self)->category = 1;
        self->ShowEvents();
        ::nfs::Named<SelectIndexFn>(&::nfs::frontend::SelectIndexAndUpdateArrows_5a5ea0)(self, 0u);
    } else if (state == 1) {
        View(self)->category = 0;
        self->ShowLocations();
        ::nfs::Named<SelectIndexFn>(&::nfs::frontend::SelectIndexAndUpdateArrows_5a5ea0)(self, 0u);
    }

    // 0x0055B4A1. The state is copied out as a byte -- `mov al,[esi+0x164]`.
    At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x46) =
        View(self)->category;

    NotifyPanel(self);
    PostPrompt(self);
}

void LeaveHeld(WorldMapScreen* self) {
    void* const registry = NFS_OBJ(publishedFrontendController);
    const char* const screen = Package(self);

    if (View(self)->placing != 0) {
        View(self)->placing = 0;
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(registry), Address(0x947e6205u), screen, -4, 0xff);
        NotifyPanel(self);
        PostPrompt(self);
        return;
    }

    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(registry), Address(0x587c018bu), screen, -4, 0xff);
}

void PlaceHeldObject(WorldMapScreen* self) {
    if (View(self)->gpsWasDisabled == 0) {
        Global<char>(NFS_AT(bss_0091CFB9)) = 1;
    }

    if (::nfs::Named<HeldFn>(&::nfs::frontend::GPS_IsEngaged)()) {
        ::nfs::Named<ClearHeldFn>(&::nfs::ai::ClearField74_41ace0)();
        ::nfs::Named<ReleaseHeldFn>(&::nfs::frontend::Release_51fa30)();
    }

    void* const carried = View(self)->selectedIcon;
    if (carried == nullptr) {
        PostPrompt(self);
        return;
    }
    void* const row = At<void*>(carried, 0x30);
    if (row == nullptr) {
        PostPrompt(self);
        return;
    }

    // 0x0055B517. Three words go to the frame in this order -- the negated
    // 0x14 first, then 0x18, then 0x10 -- and the pointer handed over is the
    // first of the three.
    float point[3];
    point[0] = -At<float>(row, 0x14);
    point[1] = At<float>(row, 0x18);
    point[2] = At<float>(row, 0x10);

    if (::nfs::CodeAt<AskPointFn>(0x0042c830u)(point, 0) == 0) {
        ::nfs::Named<PostTextFn>(&::nfs::frontend::PostLocalisedText_598a60)(
            View(self)->menu.package, Address(NFS_AT(sharedZeroSentinel)), Address(1u),
            Address(0x417b2601u), Address(0x34dc1becu), 0x7afdf4ccu);
        PostPrompt(self);
        return;
    }

    ::nfs::Named<LatchFn>(&::nfs::frontend::Latch_51fa10)(
        At<void*>(View(self)->selectedIcon, 0x30));
    SetLastButton_571eb0(Package(self), 0);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), Address(0x911ab364u),
        Package(self), -4, 0xff);
    PostPrompt(self);
}

void ToggleHeld(WorldMapScreen* self) {
    void* const registry = NFS_OBJ(publishedFrontendController);
    const char* const screen = Package(self);

    if (View(self)->placing != 0) {
        View(self)->placing = 0;
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(registry), Address(0x947e6205u), screen, -4, 0xff);
        NotifyPanel(self);
        PostPrompt(self);
        return;
    }

    View(self)->placing = 1;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(registry), Address(0x5c28136du), screen, -4, 0xff);

    void* const panel = View(self)->menu.selectedItem;
    if (panel != nullptr) {
        VirtualAt<SlotScreenFn>(panel, 0x24)(panel, View(self)->menu.package);
    }
    PostPrompt(self);
}

void StepByCounterSign(WorldMapScreen* self) {
    const long double counter = input::CursorState::Global().wheel;

    if (counter > Global<const float>(NFS_AT(sharedFloatZero))) {
        ::nfs::Named<StepQualityFn>(&::nfs::sweep18::StepQuality_552cb0)(self, -1);
        self->RecentreTrackMap();
        return;
    }

    if (counter < Global<const float>(NFS_AT(sharedFloatZero))) {
        ::nfs::Named<StepQualityFn>(&::nfs::sweep18::StepQuality_552cb0)(self, 1);
    }
    self->RecentreTrackMap();
}

void DragNodes(WorldMapScreen* self) {
    if (::nfs::Named<NameMatchesFn>(&::nfs::frontend::NameMatches_516b90)(
            NFS_OBJ(publishedFrontendController), Package(self)) == 0) {
        return;
    }

    ::nfs::frontend::UITrackMapStreamer::InitializeParts(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(View(self)->streamer));
    ::nfs::Named<EvaluateFn>(&::nfs::frontend::EvaluateBounds_552da0)(self);

    volatile float slot =
        ::nfs::frontend::UITrackMapStreamer::ReciprocalScale(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(View(self)->streamer));
    const float step = slot;

    float probe[2] = {0.0f, 0.0f};
    ::nfs::frontend::UITrackMapStreamer::ReadPan(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(View(self)->streamer), probe);

    float centre[2];
    ::nfs::Named<CornerFn>(&::nfs::frontend::ElementCentre_524ee0)(View(self)->mapWidget, &centre[0],
                                         &centre[1]);

    // The answer of this one is never read: the loop below reuses the two
    // slots it fills.
    float corner[2];
    ::nfs::Named<CornerFn>(&::nfs::frontend::ElementFarCorner_515140)(View(self)->mapWidget, &corner[0],
                                         &corner[1]);

    // The list is circular and the node is its link word less four; the head
    // link lives at this+0x154, so the sentinel node is this+0x150.
    void* const sentinel = reinterpret_cast<unsigned char*>(self) + 0x150;
    unsigned char* link = View(self)->iconHead;

    for (;;) {
        void* const node = (link != nullptr) ? (link - 4) : nullptr;
        if (node == sentinel) {
            return;
        }

        const long double rawDown = At<float>(node, 0x14);
        const long double rawAcross = At<float>(node, 0x10);
        auto* const move = VirtualAt<SlotPairFn>(node, 0x4);
        slot = rawAcross - centre[0];
        const float across = slot;
        slot = (rawDown - centre[1]) * step;
        const float down = slot;

        const long double baseAcross = static_cast<long double>(across) * step + centre[0];
        const long double baseDown = static_cast<long double>(centre[1]) + down;
        const long double widthProduct = static_cast<long double>(probe[0]) * View(self)->width;
        const long double heightProduct = static_cast<long double>(probe[1]) * View(self)->height;
        slot = widthProduct * step;
        const float slipAcross = slot;
        slot = heightProduct * step;
        const float slipDown = slot;

        // Both halves stay wide until they land in the pair, which is where
        // the original's `fstp [esp+0x14]` and `fstp [esp+0x18]` round them.
        float pair[2];
        pair[0] = baseAcross - slipAcross;
        pair[1] = baseDown - slipDown;

        move(node, pair);

        // 0x0055B837: ((step - 1) * 0x8910F0 * 0x8933D4) + 1, and the one at
        // each end is the image's own 1.0f at 0x0089096C, read twice.
        VirtualAt<SlotScalarFn>(node, 0x8)(
            node, (static_cast<long double>(step) - Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) *
                          Global<const float>(NFS_AT(sharedFloatQuarter)) *
                          Global<const float>(NFS_AT(sharedGeneralHalf)) +
                      Global<const float>(NFS_AT(sharedUnitAndBaseInterface)));

        ::nfs::Named<CornerFn>(&::nfs::frontend::ElementCentre_524ee0)(At<void*>(node, 0xc), &pair[0],
                                             &pair[1]);

        if (::nfs::Named<ClampFn>(&::nfs::frontend::ClampToBox_51fac0)(self, &pair[0], &pair[1])) {
            VirtualAt<SlotVoidFn>(node, 0x14)(node);
        } else if (At<unsigned char>(node, 0x34) == 0) {
            VirtualAt<SlotVoidFn>(node, 0x10)(node);
        }

        VirtualAt<SlotVoidFn>(node, 0xc)(node);
        link = At<unsigned char*>(node, 0x4);
    }
}

}  // namespace

void WorldMapScreen::HandleMessage(unsigned key,
                                             void* second, void* third,
                                             void* fourth) {
    auto* const self = this;
    auto* const fields = View(self);
    const unsigned char held = fields->placing;

    bool runBase = true;
    if (held == 0 && (key == static_cast<unsigned>(Message::SelectionChanged) || key == static_cast<unsigned>(Message::RefreshPrompts))) {
        runBase = false;
    }
    if (key == static_cast<unsigned>(Message::Accept)) {
        runBase = false;
    }
    if (held == 0 && key == static_cast<unsigned>(Message::ZoomAxis)) {
        runBase = false;
    }
    if (runBase) {
        menu.HandleMessage(key, second, reinterpret_cast<unsigned>(third),
                           reinterpret_cast<unsigned>(fourth));
    }

    switch (static_cast<Message>(key)) {
        case Message::ZoomOut:
            if (fields->placing == 0) {
                ::nfs::Named<StepQualityFn>(&::nfs::sweep18::StepQuality_552cb0)(self, -1);
            }
            return;

        case Message::RefreshSelection: {
            void* const panel = fields->menu.selectedItem;
            if (panel == nullptr) {
                return;
            }
            VirtualAt<SlotVoidFn>(panel, 0x28)(panel);
            return;
        }

        case Message::Accept: {
            if (fields->placing == 0) {
                PostDialogLine(self);
                return;
            }
            void* const panel = fields->menu.selectedItem;
            if (panel == nullptr) {
                return;
            }
            VirtualAt<SlotScreenKeyFn>(panel, 0x4)(panel, View(self)->menu.package,
                                                   0x0c407210u);
            void* const again = fields->menu.selectedItem;
            ShowMatching_51fa50(self, At<int>(again, 0x38), At<unsigned char>(again, 0x48));
            PostPrompt(self);
            return;
        }

        case Message::ZoomAxis:
            StepByCounterSign(self);
            return;

        case Message::NextCategory:
        case Message::PreviousCategory:
            ToggleDialogState(self);
            return;

        case Message::CloseSelection:
            SetLastButton_571eb0(Package(self),
                                                         0);
            [[fallthrough]];

        case Message::Back:
            LeaveHeld(self);
            return;

        case Message::SetGpsTarget:
            PlaceHeldObject(self);
            return;

        case Message::TogglePlacement:
            ToggleHeld(self);
            return;

        case Message::SelectionChanged:
        case Message::RefreshPrompts:
            PostPrompt(self);
            return;

        case Message::StartEvent: {
            StartMapEvent();
            return;
        }

        case Message::ZoomIn:
            if (fields->placing != 0) {
                return;
            }
            ::nfs::Named<StepQualityFn>(&::nfs::sweep18::StepQuality_552cb0)(self, 1);
            return;

        case Message::DragIcons:
            DragNodes(self);
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend
