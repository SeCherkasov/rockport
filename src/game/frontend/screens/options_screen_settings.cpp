#include "game/render/scene/frame_render_flags.h"
#include "game/render/device/render_settings_policy.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/settings/live_display_settings.h"

#include <bit>

#include "core/config.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/portoptions.h"
#include "platform/resolutions.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned index);
}
namespace nfs::frontend {

namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
void** VtableOf(void* self) {
    return *reinterpret_cast<void***>(self);
}
using RingSizeFn = unsigned NFS_THISCALL(void*, const void*);
using RingNodeFn = void* NFS_THISCALL(void*, unsigned);
using NotifyFn = void NFS_THISCALL(void*);
}  // namespace

bool UIOptionsScreen::SettingsMatch() {
    auto* const obj = static_cast<volatile UIOptionsScreen*>(this);
    void* const screen = NFS_OBJ(bss_0091CF90, .field_00);
    unsigned char* const state = At<unsigned char*>(screen, 0x10);
    switch (At<unsigned>(state, 0x24)) {
    case kGamepadOptionsPage:
    case kExtendedOptionsPage:

        return true;
    case 0:
        return reinterpret_cast<const LevelSettings*>(state + 0x4c)->Matches(
            obj->tuningSettings);
    case 1: {
        const DisplaySettings* const wanted = obj->savedDisplaySettings;
        const DisplaySettings* const current = obj->displaySettings;
        if (!wanted->Matches(current)) {
            return false;
        }
        return obj->savedDisplaySelection == obj->displaySelection;
    }
    case 3:
        return reinterpret_cast<const ControlSettings*>(state + 0x38)->Matches(
            obj->controlSettings);
    case 4:
        return reinterpret_cast<const PlayerSettings*>(
            state + Global<unsigned>(NFS_AT(bss_0091CA24)) * 0x14u + 0x80)->Matches(
            obj->playerSettings);
    case 9:
        if (!reinterpret_cast<const OnlineSettings*>(
                static_cast<unsigned char*>(screen) + 0x134)->Matches(
                obj->onlineSettings)) {
            return false;
        }
        return NFS_OBJ(bss_0091CA28, .field_00) ==
               At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x176);
    default:
        return false;
    }
}

void UIOptionsScreen::RestoreSettings() {
    auto* const obj = static_cast<volatile UIOptionsScreen*>(this);
    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    void* const screen = At<void*>(state, 0x10);
    switch (At<unsigned>(screen, 0x24)) {
    case 0:
        static_cast<LevelSettings*>(Ptr(screen, 0x4c))->CopyFrom(obj->tuningSettings);
        break;
    case 1: {
        const DisplaySettings* const source = obj->savedDisplaySettings;
        DisplaySettings* const target = obj->displaySettings;
        target->CopyFrom(source);
        obj->displaySelection = obj->savedDisplaySelection;
        CommitDisplaySettings();
        break;
    }
    case 3: {
        const ControlSettings* const source = obj->controlSettings;
        auto* const target = static_cast<ControlSettings*>(Ptr(screen, 0x38));
        target->CopyFrom(source);
        break;
    }
    case 4: {
        const PlayerSettings* const source = obj->playerSettings;
        auto* const target = reinterpret_cast<PlayerSettings*>(
            static_cast<unsigned char*>(screen) + 0x80 +
            NFS_OBJ(bss_0091CA24) * 0x14);
        target->CopyFrom(source);
        break;
    }
    case 9:
        static_cast<OnlineSettings*>(Ptr(state, 0x134))->CopyFrom(obj->onlineSettings);
        break;
    default:
        break;
    }
}

void UIOptionsScreen::RestoreDefaults() {
    void* const self = this;
    auto* const obj = static_cast<volatile UIOptionsScreen*>(this);
    void* const hub = NFS_OBJ(bss_0091CF90, .field_00);
    void* const state = At<void*>(hub, 0x10);

    switch (At<unsigned>(state, 0x24)) {
        case kGamepadOptionsPage:
            ResetGamepadOptions();
            break;

        case kExtendedOptionsPage:
            SaveGraphicsProfile(GraphicsProfile::PC);
            SaveShadowResolution(2048);
            SaveScreenCalibration(100, 100);
            SaveMotionBlur(true);
            SavePerfOverlay(false);
            break;

        case 0u:
            static_cast<LevelSettings*>(Field(state, 0x4c))->Initialize();
            break;

        case 1u: {
            ::nfs::render::RenderSettingsPolicy::SettleAdapterQuality();
            ::nfs::render::frame_render_flags::DisplayModeChangePending() = 1u;
            obj->displaySettings->CopyFrom(&LiveDisplaySettings());
            obj->displaySelection = Global<unsigned>(NFS_AT(bss_00982C00));
            break;
        }

        case 3u: {
            const unsigned char saved = At<unsigned char>(state, 0x38);
            static_cast<ControlSettings*>(Field(state, 0x38))->Initialize();
            if (!UIOptionsScreen::CanChangePrimaryControlSetting()) {
                void* const again = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
                At<unsigned char>(again, 0x38) = saved;
            }
            break;
        }

        case 4u: {
            const unsigned index = NFS_OBJ(bss_0091CA24);
            static_cast<PlayerSettings*>(Field(state, 0x80u + index * 20u))->ResetDefaults();
            break;
        }

        case 9u: {
            static_cast<OnlineSettings*>(Field(hub, 0x134))->ResetDefaults();
            void* const again = NFS_OBJ(bss_0091CF90, .field_00);
            NFS_OBJ(bss_0091CA28, .field_00) = At<unsigned char>(again, 0x176);
            break;
        }

        default:
            break;
    }

    void* const ring = Field(self, 0x2c);
    int index = 0;
    int count = static_cast<int>(
        ::nfs::CodeAt<RingSizeFn>(0x0045d3a0u)(ring, nullptr));
    while (index < count) {
        void* const node =
            ::nfs::Named<RingNodeFn>(&::nfs::stl::RingNodeAt_45d380)(ring, static_cast<unsigned>(index));
        void* const target =
            node != nullptr ? static_cast<void*>(static_cast<unsigned char*>(node) - 4)
                            : nullptr;
        void* const barred = ::nfs::Opaque(target);
        reinterpret_cast<NotifyFn*>(VtableOf(barred)[3])(barred);

        count = static_cast<int>(
            ::nfs::CodeAt<RingSizeFn>(0x0045d3a0u)(ring, nullptr));
        index = std::bit_cast<int>(static_cast<unsigned>(index) + 1u);
    }
}

void UIOptionsScreen::CommitDisplaySettings() {
    (void)CommitDisplaySettingsRegisters();
}

unsigned UIOptionsScreen::CommitDisplaySettingsRegisters() {
    auto* const obj = static_cast<volatile UIOptionsScreen*>(this);
    const DisplaySettings* const source = obj->displaySettings;
    LiveDisplaySettings().CopyFrom(source);

    if (obj->field_154 == 0) {
        const unsigned value = obj->displaySelection;
        if (obj->savedDisplaySelection != value) {
            Global<unsigned>(NFS_AT(bss_00982C00)) = value;
            ::nfs::render::RenderSettingsPolicy::ApplyTierDefaults();
        }
        NFS_OBJ(data_0090181C) = ::nfs::platform::resolutions::Normalize(
            static_cast<volatile DisplaySettings*>(obj->displaySettings)->unk_6c);
    }
    const unsigned answer = ::nfs::CodeAt<unsigned()>(0x006c1f10u)();
    ::nfs::render::frame_render_flags::DisplayModeChangePending() = 1;
    return answer;
}
}  // namespace nfs::frontend
