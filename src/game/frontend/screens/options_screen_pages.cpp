#include "game/runtime/flow/manager.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/sim/world.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/settings/audio_settings_row.h"
#include "game/frontend/settings/player_settings_row.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/race/parameters/race_parameters.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
struct PageConstruction {
    UIOptionsScreen* screen;
    void* volatile block = nullptr;
    unsigned tag = 0;
    volatile bool armed = false;

    void* Allocate(unsigned bytes, unsigned allocationTag) {
        tag = allocationTag;
        block = ::nfs::memory::runtime::Allocate(bytes);
        armed = true;
        return block;
    }
};

void ReleasePending(void* payload) {
    auto& pending = *static_cast<PageConstruction*>(payload);
    if (pending.armed) {
        pending.armed = false;
        ::nfs::memory::runtime::Release(pending.block);
    }
}

namespace Tuning {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}



using PublishFn = void(const char* screen, unsigned widget, unsigned value);



inline __attribute__((always_inline)) void* MakeWideWidget(PageConstruction& pending, unsigned vtable, unsigned tag) {
    void* const widget = pending.Allocate(0x9cu, tag);
    if (widget == nullptr) {
        pending.armed = false;
        return nullptr;
    }
    static_cast<AudioSettingsRow*>(widget)->InitializeVolume(vtable);
    pending.armed = false;
    return widget;
}

inline __attribute__((always_inline)) void* MakeNarrowWidget(PageConstruction& pending, unsigned vtable, unsigned tag) {
    void* const widget = pending.Allocate(0x5cu, tag);
    if (widget == nullptr) {
        pending.armed = false;
        return nullptr;
    }
    static_cast<AudioSettingsRow*>(widget)->InitializeChoice(vtable);
    pending.armed = false;
    return widget;
}

void Build(void* payload) {
    auto& pending = *static_cast<PageConstruction*>(payload);
    void* const self = pending.screen;
    auto* const obj = static_cast<volatile UIOptionsScreen*>(self);
    const char* const screen = At<const char*>(self, 0x10);
    if (screen != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
        if (owner != nullptr) {
            void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(0x08007b4cu);
            if (widget != nullptr && At<unsigned>(widget, 0x18) == 1u) {
                if (At<unsigned>(widget, 0x24) != 0xf37af144u) {
                    At<unsigned>(widget, 0x24) = 0xf37af144u;
                    At<unsigned>(widget, 0x1c) |= 0x02400000u;
                }
            }
        }
    }

    const unsigned value = obj->field_124 != 0u ? 0xb1426dfau
                                                               : 0x3932c2e4u;
    ::nfs::CodeAt<PublishFn>(0x00525220u)(At<const char*>(self, 0x10),
                                              0x42adb44cu, value);

    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(
        MakeWideWidget(pending, NFS_AT(rdata_0089B890, 0x80),
                       NFS_AT(rdata_0089CFF0)));
    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(
        MakeWideWidget(pending, NFS_AT(rdata_0089B890, 0x138),
                       NFS_AT(rdata_0089CFE4)));
    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(
        MakeWideWidget(pending, NFS_AT(rdata_0089B890, 0x178),
                       NFS_AT(rdata_0089CFD8)));
    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(
        MakeWideWidget(pending, NFS_AT(rdata_0089B890, 0x1b8),
                       NFS_AT(rdata_0089CFC8)));
    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(
        MakeWideWidget(pending, NFS_AT(rdata_0089B890, 0x1f8),
                       NFS_AT(rdata_0089CFB8)));

    static_cast<UIWidgetMenu*>(self)->AppendEntry(
        MakeNarrowWidget(pending, NFS_AT(rdata_0089B890, 0xc0),
                       NFS_AT(rdata_0089CFA0)));
    static_cast<UIWidgetMenu*>(self)->AppendEntry(
        MakeNarrowWidget(pending, NFS_AT(rdata_0089B890, 0xfc),
                       NFS_AT(rdata_0089CF8C)));

    if (NFS_OBJ(publishedGameFlow, .state) == 3u) {
        static_cast<UIWidgetMenu*>(self)->AppendEntry(
            MakeNarrowWidget(pending, NFS_AT(rdata_0089B890, 0x238),
                             NFS_AT(rdata_0089CF80)));
    }

    void* record = pending.Allocate(0x34u, NFS_AT(rdata_0089CF70));
    if (record != nullptr) {
        static_cast<LevelSettings*>(record)->Initialize();
    }
    static_cast<volatile UIOptionsScreen*>(self)->tuningSettings = static_cast<LevelSettings*>(record);

    const void* const source =
        static_cast<const unsigned char*>(
            At<const void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) +
        0x4c;
    static_cast<LevelSettings*>(record)->CopyFrom(
        static_cast<const LevelSettings*>(source));
}

void Construct(void* payload) {
    Build(payload);
    static_cast<PageConstruction*>(payload)->armed = false;
}
}  // namespace Tuning

namespace Control {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}


using PostFn = void(const char* screen, unsigned key, unsigned value);





void AddRow(PageConstruction& pending, void* self, unsigned vtable, unsigned tag) {
    void* row = pending.Allocate(0x5cu, tag);
    if (row != nullptr) {
        static_cast<FEToggleWidget*>(row)->Initialize(1);
        At<unsigned>(row, 0) = vtable;
    }
    pending.armed = false;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(row);
}

void Build(void* payload) {
    auto& pending = *static_cast<PageConstruction*>(payload);
    void* const self = pending.screen;
    auto* const obj = static_cast<volatile UIOptionsScreen*>(self);
    const char* const screen = At<const char*>(self, 0x10);
    if (screen != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
        if (owner != nullptr) {
            void* const node = static_cast<FEPackage*>(owner)->FindObjectByHash(0x08007b4cu);
            if (node != nullptr && At<unsigned>(node, 0x18) == 1u &&
                At<unsigned>(node, 0x24) != 0x4df98fb2u) {
                At<unsigned>(node, 0x24) = 0x4df98fb2u;
                At<unsigned>(node, 0x1c) |= 0x02400000u;
            }
        }
    }

    ::nfs::CodeAt<PostFn>(0x00525220u)(
        At<const char*>(self, 0x10), 0x42adb44cu,
        obj->field_124 != 0 ? 0x3936d9f8u : 0x01cce8c2u);

    if (UIOptionsScreen::CanChangePrimaryControlSetting()) {
        AddRow(pending, self, NFS_AT(rdata_0089B890, 0x614), NFS_AT(rdata_0089D154));
    }
    if (::nfs::sim::SimulationWorld::UserMode() != 1u) {
        AddRow(pending, self, NFS_AT(rdata_0089B890, 0x650), NFS_AT(rdata_0089D148));
    }
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x5d8), NFS_AT(rdata_0089D13C));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x68c), NFS_AT(rdata_0089D130));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x6c8), NFS_AT(rdata_0089D120));

    const bool single = ::nfs::sim::SimulationWorld::UserMode() == 1u;
    if (obj->field_124 == 0 || !single) {
        const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
        if (((flags >> 3) & 1u) == 0 && ((flags >> 6) & 1u) == 0) {
            AddRow(pending, self, NFS_AT(rdata_0089B890, 0x740), NFS_AT(rdata_0089D10C));
        }
        AddRow(pending, self, NFS_AT(rdata_0089B890, 0x704), NFS_AT(rdata_0089D0FC));
    }

    if (static_cast<volatile UIOptionsScreen*>(self)->controlSettings == nullptr) {
        void* made = pending.Allocate(0x14u, NFS_AT(rdata_0089D0E8));
        if (made != nullptr) {
            static_cast<ControlSettings*>(made)->Initialize();
        }

        auto* const sink = ::nfs::Opaque(static_cast<ControlSettings*>(made));
        static_cast<volatile UIOptionsScreen*>(self)->controlSettings = sink;

        const unsigned char* const source =
            At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x38;
        sink->CopyFrom(reinterpret_cast<const ControlSettings*>(source));
    }
}

void Construct(void* payload) {
    Build(payload);
    static_cast<PageConstruction*>(payload)->armed = false;
}
}  // namespace Control

namespace Player {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}



using ChildFn = void* NFS_THISCALL(void* self, const void* key);

using CurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

using TellFn = void(const char* screen, unsigned key, unsigned value);



constexpr auto kOwner = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kHeld = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kIndex = NFS_DATA_LOCATION(bss_0091CA24);

int HeldState() {
    void* const held = Global<void*>(NFS_LOCATION_ADDRESS(kHeld));
    if (held == nullptr) {
        return -1;
    }
    void* const object = At<void*>(held, 0x1968);
    if (object == nullptr) {
        return -1;
    }
    return static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(object)->RaceType());
}

void AddRow(PageConstruction& pending, void* self, unsigned classWord, unsigned tag) {
    void* const row = pending.Allocate(0x5cu, tag);
    if (row != nullptr) {
        static_cast<PlayerSettingsRow*>(row)->InitializeChoice(classWord);
    }
    pending.armed = false;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(row);
}

void Build(void* payload) {
    auto& pending = *static_cast<PageConstruction*>(payload);
    void* const self = pending.screen;
    auto* const uiOptionsScreen = static_cast<volatile UIOptionsScreen*>(self);

    const char* const screen = At<const char*>(self, 0x10);
    if (screen != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
        if (owner != nullptr) {
            void* const node = static_cast<FEPackage*>(owner)->FindObjectByHash(0x08007b4cu);
            if (node != nullptr && At<int>(node, 0x18) == 1 &&
                At<unsigned>(node, 0x24) != 0xd708efefu) {
                At<unsigned>(node, 0x24) = 0xd708efefu;
                At<unsigned>(node, 0x1c) =
                    At<unsigned>(node, 0x1c) | 0x02400000u;
            }
        }
    }

    ::nfs::CodeAt<TellFn>(0x00525220u)(
        At<const char*>(self, 0x10), 0x42adb44cu,
        (uiOptionsScreen->field_124 != 0u) ? 0xd9dc2f12u : 0xc055165fu);

    const char* const named = At<const char*>(self, 0x10);
    if (named != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(named);
        if (owner != nullptr) {
            void* const node = static_cast<FEPackage*>(owner)->FindObjectByHash(0x8a41f5b9u);
            if (node != nullptr) {
                void* const child = static_cast<::nfs::frontend::FEObject*>(node)->FindScript(reinterpret_cast<const void*>(0x5079c8f8u));
                if (child != nullptr) {
                    static_cast<::nfs::frontend::FEObject*>(node)->MakeScriptCurrent(child, 0);
                    At<unsigned>(child, 0x10) = 0u;
                }
            }
        }
    }

    ::nfs::CodeAt<TellFn>(0x00525220u)(
        At<const char*>(self, 0x10), 0x53bf826du,
        0x7b070984u + ((Global<unsigned>(NFS_LOCATION_ADDRESS(kIndex)) != 0u) ? 1u : 0u));

    if (HeldState() != 2) {
        AddRow(pending, self, NFS_AT(rdata_0089B890, 0x77c), NFS_AT(rdata_0089D1B8));
    }
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x7b8), NFS_AT(rdata_0089D1AC));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x7f4), NFS_AT(rdata_0089D1A0));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x830), NFS_AT(rdata_0089D194));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x8a8), NFS_AT(rdata_0089D188));
    AddRow(pending, self, NFS_AT(rdata_0089B890, 0x86c), NFS_AT(rdata_0089D180));

    if (HeldState() != 2 && HeldState() != 4) {
        AddRow(pending, self, NFS_AT(rdata_0089B890, 0x8e4), NFS_AT(rdata_0089D170));
    }

    void* const tail = pending.Allocate(0x14u, NFS_AT(rdata_0089D160));
    void* kept = nullptr;
    if (tail != nullptr) {
        static_cast<PlayerSettings*>(tail)->Initialize();
        kept = tail;
    }
    uiOptionsScreen->playerSettings = static_cast<PlayerSettings*>(kept);

    unsigned char* const source = Bytes(
        At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kOwner)), 0x10), 0x80u + Global<unsigned>(NFS_LOCATION_ADDRESS(kIndex)) * 0x14u);
    kept = ::nfs::Opaque(kept);
    static_cast<PlayerSettings*>(kept)->CopyFrom(
        reinterpret_cast<const PlayerSettings*>(source));
}

void Construct(void* payload) {
    Build(payload);
    static_cast<PageConstruction*>(payload)->armed = false;
}
}  // namespace Player

namespace Online {
template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void Build(void* payload) {
    auto& pending = *static_cast<PageConstruction*>(payload);
    void* const self = pending.screen;
    unsigned char* const at = static_cast<unsigned char*>(self);
    const unsigned first =
        at[0x124] != 0 ? 0x966c856du : ::nfs::Opaque(0xe463b5f7u);
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(at, 0x10),
                                             0x42adb44cu, first);
    unsigned char* toggle = static_cast<unsigned char*>(
        pending.Allocate(0x5cu, NFS_AT(rdata_0089D1D8)));
    if (toggle != nullptr) {
        reinterpret_cast<FEToggleWidget*>(toggle)->Initialize(1u);
        At<unsigned>(toggle, 0x0) = NFS_AT(rdata_0089B890, 0x920);
    } else {
        toggle = nullptr;
    }
    pending.armed = false;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(toggle);
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(at, 0x10),
                                             0x42adb44cu, 0x22b1c2e6u);
    void* settings = pending.Allocate(0x100u, NFS_AT(rdata_0089D1C8));
    if (settings != nullptr) {
        static_cast<OnlineSettings*>(settings)->Initialize();
    } else {
        settings = nullptr;
    }
    static_cast<volatile UIOptionsScreen*>(self)->onlineSettings = static_cast<OnlineSettings*>(settings);
    static_cast<OnlineSettings*>(settings)->CopyFrom(
        reinterpret_cast<const OnlineSettings*>(
            static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134));
}
void Construct(void* payload) {
    Build(payload);
    static_cast<PageConstruction*>(payload)->armed = false;
}
}  // namespace Online
}  // namespace

void UIOptionsScreen::BuildTuningPage() {
    PageConstruction pending{this};
    platform::RunWithRuntimeCleanup(Tuning::Construct, ReleasePending, &pending);
}

void UIOptionsScreen::BuildControlPage() {
    PageConstruction pending{this};
    platform::RunWithRuntimeCleanup(Control::Construct, ReleasePending, &pending);
}

void UIOptionsScreen::BuildPlayerPage() {
    PageConstruction pending{this};
    platform::RunWithRuntimeCleanup(Player::Construct, ReleasePending, &pending);
}

void UIOptionsScreen::BuildOnlinePage() {
    PageConstruction pending{this};
    platform::RunWithRuntimeCleanup(Online::Construct, ReleasePending, &pending);
}
}  // namespace nfs::frontend
