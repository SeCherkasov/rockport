#include "game/frontend/packages/fepackage.h"
#include "game/render/device/render_settings_policy.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/settings/video_settings_row.h"
#include <cstdio>
#include <array>
#include <cstring>
#include "core/config.h"
#include "game/frontend/portoptions.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/settings/live_display_settings.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);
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


using PostEventFn = void(const char* screen, unsigned subject, unsigned event);


struct DisplayConstruction {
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
    auto& construction = *static_cast<DisplayConstruction*>(payload);
    if (construction.armed) {
        construction.armed = false;
        ::nfs::memory::runtime::Release(construction.block);
    }
}

using NotifyFn = void NFS_THISCALL(void* self, void* entry);

void* EntryOfKind(void* self, unsigned key, int kind) {
    const char* const screen = At<const char*>(self, 0x10);
    if (screen == nullptr) {
        return nullptr;
    }
    void* const owner =
        ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return nullptr;
    }
    void* const found = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (found == nullptr) {
        return nullptr;
    }
    if (At<int>(found, 0x18) != kind) {
        return nullptr;
    }
    return found;
}

void MakeTemplatedBlock(DisplaySettings* volatile& target,
                        volatile unsigned& selection) {
    void* const taken = ::nfs::memory::runtime::Allocate(0x84u);
    DisplaySettings* made = static_cast<DisplaySettings*>(taken);
    if (made != nullptr) {
        made->Initialize();
    } else {
        made = ::nfs::Opaque(static_cast<DisplaySettings*>(nullptr));
    }
    target = made;
    made->CopyFrom(&LiveDisplaySettings());
    selection = Global<unsigned>(NFS_AT(bss_00982C00));
}

void AddWide(DisplayConstruction& construction, void* self, unsigned flag,
             unsigned vtable, unsigned tag) {
    void* made = construction.Allocate(0x9cu, tag);
    if (made != nullptr) {
        static_cast<VideoSettingsRow*>(made)->InitializeSlider(flag, vtable);
    } else {
        made = ::nfs::Opaque(static_cast<void*>(nullptr));
    }
    construction.armed = false;
    static_cast<UIWidgetMenu*>(self)->AppendNumberedRow(made);
}

void AddNarrow(DisplayConstruction& construction, void* self, unsigned char flag,
               unsigned vtable, unsigned tag) {
    void* made = construction.Allocate(0x5cu, tag);
    if (made != nullptr) {
        static_cast<VideoSettingsRow*>(made)->InitializeChoice(flag, vtable);
    } else {
        made = ::nfs::Opaque(static_cast<void*>(nullptr));
    }
    construction.armed = false;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(made);
}

unsigned NFS_THISCALL DrawScreenMode(void* self) {
    using FormatFn = int(void*, const char*, ...);
    const char* value = "Fullscreen";
    switch (::nfs::ConfiguredScreenMode()) {
    case ::nfs::ScreenMode::Borderless:
        value = "Borderless";
        break;
    case ::nfs::ScreenMode::Windowed:
        value = "Windowed";
        break;
    case ::nfs::ScreenMode::Fullscreen:
        break;
    }
    if (void* const label = At<void*>(self, 0x2c)) {
        ::nfs::frontend::FEString::Format(label, "%s", "Window Mode");
    }
    if (void* const label = At<void*>(self, 0x30)) {
        ::nfs::frontend::FEString::Format(label, "%s", value);
    }
    return 0u;
}

unsigned NFS_THISCALL ActScreenMode(void* self, unsigned, unsigned key) {
    constexpr unsigned kDecrease = 0x9120409eu;
    constexpr unsigned kIncrease = 0xb5971bf1u;
    if (key == kDecrease || key == kIncrease) {
        const unsigned current = static_cast<unsigned>(::nfs::ConfiguredScreenMode());
        const unsigned next = (current + (key == kDecrease ? 2u : 1u)) % 3u;
        if (::nfs::SaveScreenMode(static_cast<::nfs::ScreenMode>(next))) {
#ifdef _WIN32
            NFS_OBJ(bss_00982BF0) = next == static_cast<unsigned>(::nfs::ScreenMode::Windowed);
#endif
        }
    }
    At<unsigned char>(self, 0x2a) = 1u;
    using KeyFn = void NFS_THISCALL(void*, unsigned);
    void** const table = *reinterpret_cast<void***>(self);
    reinterpret_cast<KeyFn*>(table[14])(self, key);
    return DrawScreenMode(self);
}

void AddScreenMode(void* self) {
    static void* table[15];
    static bool initialized = false;
    if (!initialized) {
        void* const* const resolution =
            reinterpret_cast<void* const*>(NFS_AT(rdata_0089B890, 0x274));
        for (unsigned slot = 0; slot < 15u; ++slot) {
            table[slot] = resolution[slot];
        }
        table[1] = reinterpret_cast<void*>(&ActScreenMode);
        table[3] = reinterpret_cast<void*>(&DrawScreenMode);
        initialized = true;
    }
    void* const row = ::nfs::memory::runtime::Allocate(0x5cu);
    if (row == nullptr) {
        return;
    }
    static_cast<FEToggleWidget*>(row)->Initialize(1);
    At<void*>(row, 0) = table;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(row);
}

void LimitPortRowLabel(void* self) {
    void* const label = At<void*>(self, 0x2c);
    if (!label) return;
    void* const placement = At<void*>(label, 0x2c);
    if (!placement) return;

    // Preserve the stock row's right-aligned name anchor. Arrow geometry
    // belongs to the value column and must not shift custom names left.
    const float room = At<float>(self, 0x34);
    const float scale = __builtin_fabsf(At<float>(placement, 0x38));
    if (room > 1.0f && scale > 0.0f)
        At<unsigned>(label, 0x74) = static_cast<unsigned>(room / scale);
}
void NFS_THISCALL LayoutPortOption(void* self) {

    using LayoutFn = void NFS_THISCALL(void*);
    auto* stock = reinterpret_cast<void* const*>(NFS_AT(rdata_0089B890, 0x274));
    reinterpret_cast<LayoutFn*>(stock[4])(self);
    LimitPortRowLabel(self);
}
enum class PortOption { Overlay, Shadows, Gamma, Brightness, MotionBlur, Gamepad, LeftDeadzone, RightDeadzone, VSync, FpsLimit, GraphicsProfile };
constexpr std::array<int, 8> kFpsLimits = {-1, 0, 30, 40, 60, 90, 120, 144};

constexpr int NextFpsLimit(int current, bool previous) {
    if (previous) {
        for (auto it = kFpsLimits.rbegin(); it != kFpsLimits.rend(); ++it)
            if (*it < current) return *it;
        return kFpsLimits.back();
    }
    for (int rate : kFpsLimits)
        if (rate > current) return rate;
    return kFpsLimits.front();
}

static_assert(NextFpsLimit(30, false) == 40 && NextFpsLimit(60, true) == 40);
static_assert(NextFpsLimit(120, false) == 144 && NextFpsLimit(144, true) == 120);
static_assert(NextFpsLimit(144, false) == -1 && NextFpsLimit(-1, true) == 144);
static_assert(NextFpsLimit(-1, false) == 0 && NextFpsLimit(0, false) == 30);

void* g_graphicsProfileOption = nullptr;
std::array<char, 64> g_graphicsProfileScreen{};
void* g_graphicsProfilePackage = nullptr;
void* g_graphicsProfileOwner = nullptr;
void* g_graphicsProfileSelectionSlot = nullptr;
GraphicsProfile g_displayedGraphicsProfile = GraphicsProfile::PC;

template <PortOption option>
unsigned NFS_THISCALL DrawPortOption(void* self) {
    const char* title;
    const char* value;
    char formatted[32]{};
    if constexpr (option == PortOption::GraphicsProfile) {
        title = "Graphics profile";
        const auto profile = ConfiguredGraphicsProfile();
        value = profile == GraphicsProfile::PC ? "PC" :
            profile == GraphicsProfile::Xbox360 ? "Xbox 360" : "Enhanced";
    } else if constexpr (option == PortOption::Overlay) {
        title = "Performance overlay";
        value = PerfOverlayEnabled() ? "On" : "Off";
    } else if constexpr (option == PortOption::Shadows) {
        title = "Shadow resolution";
        const unsigned resolution = ShadowResolution();
        value = resolution == 1024 ? "PC" : resolution == 2048 ? "Xbox" : "Ultra";
    } else if constexpr (option == PortOption::Gamma || option == PortOption::Brightness) {
        title = option == PortOption::Gamma ? "Gamma" : "Brightness";
        const int percent = option == PortOption::Gamma
            ? ScreenGammaPercent() : ScreenBrightnessPercent();
        std::snprintf(formatted, sizeof(formatted), "%d%%", percent);
        value = formatted;
    } else if constexpr (option == PortOption::Gamepad) {
        title = "Gamepad icons";
        value = GamepadIcons() == 1 ? "Xbox" : GamepadIcons() == 2 ? "PlayStation" : GamepadIcons() == 4 ? "Switch" : "None";
    } else if constexpr (option == PortOption::LeftDeadzone || option == PortOption::RightDeadzone) {
        title = option == PortOption::RightDeadzone ? "Right stick deadzone" : "Left stick deadzone";
        std::snprintf(formatted, sizeof(formatted), "%u%%", option == PortOption::RightDeadzone ?
            RightStickDeadzone() : LeftStickDeadzone());
        value = formatted;
    } else if constexpr (option == PortOption::VSync) {
        title = "VSync";
        value = VSyncEnabled() ? "On" : "Off";
    } else if constexpr (option == PortOption::FpsLimit) {
        title = "FPS limit";
        const int rate = ConfiguredFpsLimit();
        if (rate == -1) value = "Auto";
        else if (!rate) value = "Unlimited";
        else { std::snprintf(formatted, sizeof(formatted), "%d", rate); value = formatted; }
    } else {
        title = "Motion Blur";
        value = MotionBlurEnabled() ? "Enabled" : "Disabled";
    }
    if (void* label = At<void*>(self, 0x2c))
        ::nfs::frontend::FEString::Format(label, "%s", title);
    if (void* field = At<void*>(self, 0x30))
        ::nfs::frontend::FEString::Format(field, "%s", value);
    LimitPortRowLabel(self);
    return 0;
}

template <PortOption option>
unsigned NFS_THISCALL ActPortOption(void* self, unsigned, unsigned key) {
    if (key == 0x9120409eu || key == 0xb5971bf1u) {
        if constexpr (option == PortOption::GraphicsProfile) {
            constexpr GraphicsProfile profiles[] = {
                GraphicsProfile::PC, GraphicsProfile::Xbox360, GraphicsProfile::Enhanced};
            const unsigned index = static_cast<unsigned>(ConfiguredGraphicsProfile());
            SaveGraphicsProfile(profiles[(index + (key == 0x9120409eu ? 2 : 1)) % 3]);
        } else if constexpr (option == PortOption::Overlay) {
            SavePerfOverlay(!PerfOverlayEnabled());
        } else if constexpr (option == PortOption::Gamma || option == PortOption::Brightness) {
            int gamma = ScreenGammaPercent();
            int brightness = ScreenBrightnessPercent();
            int& value = option == PortOption::Gamma ? gamma : brightness;
            const int next = value + (key == 0x9120409eu ? -5 : 5);
            value = next < 50 ? 50 : next > 150 ? 150 : next;
            SaveScreenCalibration(gamma, brightness);
        } else if constexpr (option == PortOption::MotionBlur) {
            SaveMotionBlur(!MotionBlurEnabled());
        } else if constexpr (option == PortOption::Gamepad) {
            SaveGamepadIcons((GamepadIcons() - 1 + (key == 0x9120409eu ? 3 : 1)) % 4 + 1);
        } else if constexpr (option == PortOption::LeftDeadzone || option == PortOption::RightDeadzone) {
            constexpr bool right = option == PortOption::RightDeadzone;
            const unsigned old = right ? RightStickDeadzone() : LeftStickDeadzone();
            const unsigned next = key == 0x9120409eu ? (old < 5 ? 0 : old - 5) : (old > 45 ? 50 : old + 5);
            SaveStickDeadzone(right, next);
        } else if constexpr (option == PortOption::VSync) {
            SaveVSync(!VSyncEnabled());
        } else if constexpr (option == PortOption::FpsLimit) {
            SaveFpsLimit(NextFpsLimit(ConfiguredFpsLimit(), key == 0x9120409eu));
        } else {
            constexpr unsigned sizes[] = {1024, 2048, 4096};
            const unsigned resolution = ShadowResolution();
            const unsigned index = resolution == 1024 ? 0 : resolution == 2048 ? 1 : 2;
            SaveShadowResolution(sizes[(index + (key == 0x9120409eu ? 2 : 1)) % 3]);
        }
    }
    At<unsigned char>(self, 0x2a) = 1;
    using KeyFn = void NFS_THISCALL(void*, unsigned);
    auto** table = *reinterpret_cast<void***>(self);
    reinterpret_cast<KeyFn*>(table[14])(self, key);
    const unsigned result = DrawPortOption<option>(self);
    if constexpr (option == PortOption::GraphicsProfile)
        g_displayedGraphicsProfile = ConfiguredGraphicsProfile();
    return result;
}

template <PortOption option>
void AddPortOption(void* self) {
    static void* table[15];
    static bool initialized = false;
    if (!initialized) {
        auto* source = reinterpret_cast<void* const*>(NFS_AT(rdata_0089B890, 0x274));
        for (unsigned i = 0; i < 15; ++i) table[i] = source[i];
        table[1] = reinterpret_cast<void*>(&ActPortOption<option>);
        table[3] = reinterpret_cast<void*>(&DrawPortOption<option>);
        table[4] = reinterpret_cast<void*>(&LayoutPortOption);
        initialized = true;
    }
    void* row = ::nfs::memory::runtime::Allocate(0x5cu);
    if (!row) return;
    static_cast<FEToggleWidget*>(row)->Initialize(1);
    At<void*>(row, 0) = table;
    static_cast<UIWidgetMenu*>(self)->AppendEntry(row);
    if constexpr (option == PortOption::GraphicsProfile) {
        const char* const screen = At<const char*>(self, 0x10);
        std::size_t length = 0;
        if (screen != nullptr) {
            while (length + 1 < g_graphicsProfileScreen.size() && screen[length] != '\0') ++length;
        }
        g_graphicsProfileOption = row;
        g_graphicsProfileScreen.fill('\0');
        if (screen != nullptr && length + 1 < g_graphicsProfileScreen.size())
            std::memcpy(g_graphicsProfileScreen.data(), screen, length + 1);
        g_graphicsProfileOwner = self;
        g_graphicsProfileSelectionSlot = static_cast<unsigned char*>(self) + 0x144u;
        g_graphicsProfilePackage = g_graphicsProfileScreen[0] != '\0'
            ? ScreenPackageStack::FindCurrentPackage(g_graphicsProfileScreen.data()) : nullptr;
        g_displayedGraphicsProfile = ConfiguredGraphicsProfile();
    }
}

unsigned char Positive(unsigned address) {
    return Global<int>(address) > 0 ? 1u : 0u;
}

}

void ForgetGraphicsProfileOption(void* owner) {
    if (owner != nullptr && g_graphicsProfileOwner != owner) return;
    g_graphicsProfileOption = nullptr;
    g_graphicsProfileScreen.fill('\0');
    g_graphicsProfilePackage = nullptr;
    g_graphicsProfileOwner = nullptr;
    g_graphicsProfileSelectionSlot = nullptr;
}

void RefreshGraphicsProfileOption() {
    if (!g_graphicsProfileOption || g_graphicsProfileScreen[0] == '\0' ||
        !g_graphicsProfilePackage || !g_graphicsProfileOwner)
        return;
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    void* const currentMode = settings ? At<void*>(settings, 0x10) : nullptr;
    void* const currentSelectionSlot = Global<void*>(NFS_AT(bss_0091CA20));
    if (!currentMode || At<unsigned>(currentMode, 0x24) != kExtendedOptionsPage ||
        currentSelectionSlot != g_graphicsProfileSelectionSlot ||
        ScreenPackageStack::FindCurrentPackage(g_graphicsProfileScreen.data()) != g_graphicsProfilePackage) {
        ForgetGraphicsProfileOption(nullptr);
        return;
    }
    const auto configured = ConfiguredGraphicsProfile();
    if (configured == g_displayedGraphicsProfile) return;
    DrawPortOption<PortOption::GraphicsProfile>(g_graphicsProfileOption);
    g_displayedGraphicsProfile = configured;
}

void NFS_THISCALL BuildPortControlRows(void* self) {
    ForgetGraphicsProfileOption(nullptr);

    if (void* title = EntryOfKind(self, 0x08007b4cu, 1)) {
        At<unsigned>(title, 0x24) = 0x4df98fb2u;
        At<unsigned>(title, 0x1c) |= 0x02400000u;
    }

    ::nfs::CodeAt<PostEventFn>(0x00525220u)(At<const char*>(self, 0x10),
        0x42adb44cu, kGamepadOptionsTitle);
    AddPortOption<PortOption::Gamepad>(self);
    AddPortOption<PortOption::LeftDeadzone>(self);
    AddPortOption<PortOption::RightDeadzone>(self);
    if (void* const hint = EntryOfKind(self, 0xce757c8au, 2))
        FEString::Format(hint, "%s", "");
}

void NFS_THISCALL BuildExtendedOptionsRows(void* self) {
    ForgetGraphicsProfileOption(nullptr);

    if (void* title = EntryOfKind(self, 0x08007b4cu, 1)) {
        At<unsigned>(title, 0x24) = 0xf37af144u;
        At<unsigned>(title, 0x1c) |= 0x02400000u;
    }

    ::nfs::CodeAt<PostEventFn>(0x00525220u)(At<const char*>(self, 0x10),
        0x42adb44cu, kExtendedOptionsTitle);
    AddPortOption<PortOption::GraphicsProfile>(self);
    AddPortOption<PortOption::Shadows>(self);
    AddPortOption<PortOption::Gamma>(self);
    AddPortOption<PortOption::Brightness>(self);
    AddPortOption<PortOption::MotionBlur>(self);
    AddPortOption<PortOption::Overlay>(self);
}

namespace {
void BuildDisplay(void* payload) {
    auto& construction = *static_cast<DisplayConstruction*>(payload);
    void* const self = construction.screen;
    auto* const obj = static_cast<volatile UIOptionsScreen*>(self);

    void* const tagged = EntryOfKind(self, 0x08007b4cu, 1);
    if (tagged != nullptr && At<unsigned>(tagged, 0x24) != 0x8a006328u) {
        At<unsigned>(tagged, 0x24) = 0x8a006328u;
        At<unsigned>(tagged, 0x1c) |= 0x2400000u;
    }

    ::nfs::CodeAt<PostEventFn>(0x00525220u)(
        At<const char*>(self, 0x10), 0x42adb44cu,
        obj->field_124 != 0 ? 0xd94ea03fu : 0x48478029u);

    if (obj->displaySettings == nullptr) {
        MakeTemplatedBlock(obj->displaySettings, obj->displaySelection);
    }
    if (obj->savedDisplaySettings == nullptr) {
        MakeTemplatedBlock(obj->savedDisplaySettings, obj->savedDisplaySelection);
    }

    void* const listed = EntryOfKind(self, 0xce757c8au, 2);

    if (obj->field_154 == 0) {
        AddWide(construction, self, 1u, NFS_AT(rdata_0089B890, 0x2b0), NFS_AT(rdata_0089D0D8));
        AddNarrow(construction, self, 1, NFS_AT(rdata_0089B890, 0x274), NFS_AT(rdata_0089D0C4));
        AddScreenMode(self);
        if (listed == nullptr) {
            return;
        }
        At<unsigned>(listed, 0x60) = 0x1459065cu;
    } else {
        AddNarrow(construction, self, 1, NFS_AT(rdata_0089B890, 0x274), NFS_AT(rdata_0089D0C4));
        AddPortOption<PortOption::VSync>(self);
        AddPortOption<PortOption::FpsLimit>(self);
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_00901890)),
            NFS_AT(rdata_0089B890, 0x3e8),
            NFS_AT(rdata_0089D0B4));
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_009018A0)),
            NFS_AT(rdata_0089B890, 0x428),
            NFS_AT(rdata_0089D0A0));
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_0090187C)),
            NFS_AT(rdata_0089B890, 0x3a8),
            NFS_AT(rdata_0089D08C));
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_0090185C)),
            NFS_AT(rdata_0089B890, 0x4e0),
            NFS_AT(rdata_0089D078));
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_009018B8)),
            NFS_AT(rdata_0089B890, 0x598),
            NFS_AT(rdata_0089D068));
        AddNarrow(
            construction,
            self,
            Positive(NFS_AT(data_00901880)),
            NFS_AT(rdata_0089B890, 0x36c),
            NFS_AT(rdata_0089D05C));
        AddNarrow(
            construction,
            self,
            render::RenderSettingsPolicy::CarEnvironmentMapLimit() > 0,
            NFS_AT(rdata_0089B890, 0x330),
            NFS_AT(rdata_0089D048));
        AddWide(
            construction,
            self,
            Positive(NFS_AT(data_00901844)),
            NFS_AT(rdata_0089B890, 0x2f0),
            NFS_AT(rdata_0089D034));
        AddNarrow(
            construction,
            self,
            Positive(NFS_AT(data_00901898)),
            NFS_AT(rdata_0089B890, 0x520),
            NFS_AT(rdata_0089D024));
        AddNarrow(
            construction,
            self,
            Positive(NFS_AT(data_00901884)),
            NFS_AT(rdata_0089B890, 0x468),
            NFS_AT(rdata_0089D014));
        AddNarrow(
            construction,
            self,
            Positive(NFS_AT(data_009018B0)),
            NFS_AT(rdata_0089B890, 0x55c),
            NFS_AT(rdata_0089D000));
        if (listed == nullptr) {
            return;
        }
        At<unsigned>(listed, 0x60) = 0x9c88b5c8u;
    }

    At<unsigned>(listed, 0x1c) |= 0x400000u;
    void* const watcher = NFS_OBJ(bss_0091DD08);
    if (watcher != nullptr) {
        NotifyFn* const notify =
            *reinterpret_cast<NotifyFn**>(*reinterpret_cast<void**>(watcher));
        notify(watcher, listed);
    }
    At<unsigned>(listed, 0x1c) =
        (At<unsigned>(listed, 0x1c) & 0xfffffffdu) | 0x400000u;
}

void ConstructDisplay(void* payload) {
    BuildDisplay(payload);
    static_cast<DisplayConstruction*>(payload)->armed = false;
}
}  // namespace

void UIOptionsScreen::BuildDisplayPage() {
    DisplayConstruction construction{this};
    platform::RunWithRuntimeCleanup(ConstructDisplay, ReleasePending, &construction);
}

}
