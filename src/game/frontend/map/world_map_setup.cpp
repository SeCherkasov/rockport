#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/session/session_race_settings.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/map/world_map_detail.h"
#include "game/race/parameters/race_parameters.h"
namespace nfs::frontend {

}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl


namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world

namespace nfs::frontend {
namespace {
struct StreamerConstruction { void* block; void* result; bool armed; };
void ConstructStreamer(void* payload) {
    auto& state = *static_cast<StreamerConstruction*>(payload);
    if (state.block != nullptr) {
        state.result = ::nfs::frontend::UITrackMapStreamer::Construct(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(state.block));
    }
    state.armed = false;
}
void ReleaseStreamerPlacement(void* payload) {
    auto& state = *static_cast<StreamerConstruction*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
void* CreateStreamer() {
    StreamerConstruction state{memory::runtime::Allocate(0xd0), nullptr, true};
    platform::RunWithRuntimeCleanup(ConstructStreamer, ReleaseStreamerPlacement, &state);
    return state.result;
}

using SetTransformTargetFn = void NFS_THISCALL(void* cubic, const float* value);

[[gnu::always_inline]] inline unsigned char* FindWidget(WorldMapScreen* self,
                                                         unsigned hash) {
    const char* const name = Package(self);
    if (name == nullptr) {
        return nullptr;
    }
    void* const package = LookupName(NFS_OBJ(publishedFrontendController), name);
    if (package == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(FindByMatcher(package, reinterpret_cast<const void*>(hash)));
}

[[gnu::always_inline]] inline void SetWidgetImage(WorldMapScreen* self,
                                                   unsigned hash) {
    unsigned char* const object = FindWidget(self, hash);
    if (object == nullptr || At<int>(object, 0x18) != 1 ||
        At<unsigned>(object, 0x24) == hash) {
        return;
    }
    const unsigned flags = At<unsigned>(object, 0x1c) | 0x2400000u;
    At<unsigned>(object, 0x24) = hash;
    At<unsigned>(object, 0x1c) = flags;
}

[[gnu::always_inline]] inline void SnapMapTransform(unsigned char* cubic, bool verticalFirst = false) {
    const unsigned x = At<unsigned>(cubic, 0x8);
    const unsigned y = At<unsigned>(cubic, 0xc);
    if (verticalFirst) {
        At<unsigned>(cubic, 0x4) = y;
        At<unsigned>(cubic, 0x0) = x;
    } else {
        At<unsigned>(cubic, 0x0) = x;
        At<unsigned>(cubic, 0x4) = y;
    }
    At<unsigned short>(cubic, 0x28) = 0;
    const unsigned w = At<unsigned>(cubic, 0x38);
    const unsigned z = At<unsigned>(cubic, 0x34);
    At<unsigned>(cubic, 0x2c) = z;
    At<unsigned>(cubic, 0x30) = w;
    At<unsigned short>(cubic, 0x54) = 0;
}

}  // namespace

using ScreenOperationFn = void NFS_THISCALL(void* self);
using BindWidgetCoordinateFn = void(void* object, void* first, void* second);
using FindTrackFn = void*(int track);
using QueryObjectFn = void* NFS_THISCALL(void* object);
using QueryValueFn = int NFS_THISCALL(void* object);
using FindPlayerInterfaceFn = void* NFS_THISCALL(void* list, unsigned type);

// Native Setup55B8C0 keeps these stages in this order. The race pointer
// captured during streamer initialization stays held through category filling.
void WorldMapScreen::Setup() {
    BindMapWidgets();
    void* const race = ConstructMapStreamer();
    FillInitialCategory(race);
    ApplyInitialZoom();
}

void WorldMapScreen::BindMapWidgets() {
    auto* const self = this;
    auto* const fields = View(self);
    menu.SetInitialPositions();
    SetWidgetImage(self, 0x5bcu);
    SetWidgetImage(self, 0x682u);
    SetWidgetImage(self, 0xfbb0b78eu);
    unsigned char* const at = reinterpret_cast<unsigned char*>(self);
    fields->mapWidget = FindWidget(self, 0x0f365871u);
    ::nfs::CodeAt<BindWidgetCoordinateFn>(0x00514fd0u)(fields->mapWidget, at + 0x144,
                                      at + 0x148);
    ::nfs::CodeAt<BindWidgetCoordinateFn>(0x00515520u)(fields->mapWidget, at + 0x14c,
                                      at + 0x150);
    fields->legendMenu = FindWidget(self, 0xf156f6c5u);
}

void* WorldMapScreen::ConstructMapStreamer() {
    auto* const self = this;
    auto* const fields = View(self);
    const unsigned char tier = At<unsigned char>(
        At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xb0);
    int zoom = 0;
    if (tier > 0xc) {
        zoom = 1;
    } else if (tier > 8) {
        zoom = 2;
    }
    void* const streamer = CreateStreamer();
    void* const object = fields->mapWidget;
    fields->streamer = static_cast<unsigned char*>(streamer);
    void* const race = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    ::nfs::frontend::UITrackMapStreamer::Attach(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(streamer),
        race,
        object,
        nullptr,
        reinterpret_cast<void*>(static_cast<unsigned>(zoom)));
    unsigned char* cubic = fields->streamer + 0x1c;
    At<unsigned>(cubic, 0x24) = 0x3f000000u;
    At<unsigned>(cubic, 0x50) = 0x3f000000u;
    cubic = fields->streamer + 0x74;
    At<unsigned>(cubic, 0x24) = 0x3f000000u;
    At<unsigned>(cubic, 0x50) = 0x3f000000u;
    float value[2];
    unsigned char* map = fields->streamer;
    At<unsigned char>(map, 0xcc) = 0;
    value[0] = 1.0f;
    value[1] = 1.0f;
    CodeAt<SetTransformTargetFn>(0x00651550u)(map + 0x1c, value);
    SnapMapTransform(map + 0x1c, true);
    map = fields->streamer;
    At<unsigned char>(map, 0xcc) = 0;
    value[0] = 0.5f;
    value[1] = 0.5f;
    CodeAt<SetTransformTargetFn>(0x00651550u)(map + 0x74, value);
    SnapMapTransform(map + 0x74);
    return race;
}

void WorldMapScreen::FillInitialCategory(void* race) {
    auto* const self = this;
    auto* const fields = View(self);
    if (race != nullptr) {
        fields->raceType = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType());
    } else {
        fields->raceType = -1;
    }
    View(self)->trackInfo =
        ::nfs::Named<FindTrackFn>(&::nfs::world::FindByCode_722840)(static_cast<int>(race::SessionRaceSettings::Current().trackCode));
    ::nfs::Named<ScreenOperationFn>(&::nfs::frontend::AddPlayerCar_530f40)(self);
    void* const players = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    void* const player = Slot<QueryObjectFn>(players, 0x4)(players);
    void* const found = ::nfs::Named<FindPlayerInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(player, 0x4), CodeAddress(0x004040e0u));
    if (found != nullptr) {
        void* const inner = Slot<QueryObjectFn>(found, 0xac)(found);
        if (Slot<QueryValueFn>(inner, 0xa0)(inner) != 0) {
            fields->category = 3;
        }
    }
    if (fields->category != 3) {
        fields->category = At<unsigned char>(
            At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x46);
    }
    switch (fields->category) {
    case 0:
        fields->zoomLevel = At<unsigned char>(
            At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x44);
        FEObject::ShowTree(reinterpret_cast<FEObject*>(fields->legendMenu));
        self->AddIcons(0xa);
        self->AddIcons(0x8);
        self->AddIcons(0x9);
        break;
    case 1:
        fields->zoomLevel = At<unsigned char>(
            At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x44);
        self->ShowEvents();
        break;
    case 3:
        fields->zoomLevel = At<unsigned char>(
            At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x45);
        self->ShowPursuit();
        break;
    default:
        break;
    }
}

void WorldMapScreen::ApplyInitialZoom() {
    auto* const self = this;
    auto* const fields = View(self);
    self->PanToPlayer();
    float scale;
    switch (fields->zoomLevel) {
    case 1:
        scale = NFS_OBJ(earlySharedFloatTwo);
        break;
    case 2:
        scale = NFS_OBJ(rdata_0089B1F0, .field_00);
        break;
    case 3:
        scale = NFS_OBJ(earlySharedFloatFive);
        break;
    default:
        scale = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
        break;
    }
    const long double factor =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / scale;
    float target[2];
    target[0] = static_cast<float>(factor);
    target[1] = static_cast<float>(factor);
    unsigned char* const map = fields->streamer;
    CodeAt<SetTransformTargetFn>(0x00651550u)(map + 0x1c, target);
    SnapMapTransform(map + 0x1c);
    menu.SetInitialOption(0);
    self->PublishPrompts();
}

}  // namespace nfs::frontend
