#pragma once

#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/input/native_driving_input.h"
#include <array>

namespace nfs::audio { class NativeFrontendSound; }

namespace nfs::frontend::native {
class NativeTextResources;

// PCControllerScreen (545FE0): the authored eight-row, two-column binding UI.
class NativeMenuControls {
public:
    void SetNavigationSound(audio::NativeFrontendSound* sound) { navigationSound_=sound; }
    enum class CaptureResult { Ignored, Assigned, Cancelled };
    static bool Matches(std::string_view);
    bool BindPackage(NativePackage&, const NativeTextResources&,
        std::span<const std::uint8_t> profile, bool gamepadConnected, std::string& error);
    bool HandleMessage(MainMenuEvent);
    void Update(float);
    bool Capturing() const { return capturing_; }
    CaptureResult Capture(const input::Binding&);
    bool GamepadMode() const { return gamepad_; }
    void SetGamepadConnected(bool connected);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    bool TakeDefaultsPrompt();
    void RestoreDefaults();
    bool TakeDeviceSwitchPrompt();
    void ConfirmDeviceSwitch(bool keepChanges);
    bool TakeGamepadOptionsRequest();
    bool Dirty() const;
    bool WriteProfile(std::span<std::uint8_t>, std::string& error) const;
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    MainMenuTransition TakeTransition();
    unsigned SelectedAction() const { return selected_; }
    unsigned SelectedColumn() const { return column_; }
private:
    using Bindings = std::array<std::array<input::Binding, 4>, input::native::kDrivingActions>;
    void Publish();
    void Select(unsigned action, unsigned column);
    void SwitchDevice();
    void BeginCapture();
    void EndCapture();
    void ClearBinding();
    void Close();
    bool ModeDirty() const;
    unsigned ActionCount() const { return gamepad_ ? 19u : 18u; }
    void Label(unsigned hash, std::string_view value, unsigned language = 0xffffffffu);
    NativePackage* package_ = nullptr;
    audio::NativeFrontendSound* navigationSound_=nullptr;
    const NativeTextResources* text_ = nullptr;
    Bindings bindings_{}, initial_{}, snapshot_{}, defaults_{};
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
    unsigned padHash_ = 0xffffffffu;
    unsigned selected_ = 0, column_ = 0, first_ = 0;
    bool gamepad_ = false, connected_ = false, capturing_ = false, closing_ = false;
    bool defaultsPrompt_ = false, deviceSwitchPrompt_ = false, gamepadOptions_ = false;
    std::uint8_t padOption_ = 1, initialPadOption_ = 1, snapshotPadOption_ = 1;
};
}
