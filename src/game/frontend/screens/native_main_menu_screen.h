#pragma once

#include "game/frontend/packages/native_package.h"
#include "game/camera/controllers/camera_motion_curves.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::frontend::native {

struct MainMenuContext {
    bool restricted = false;
    bool networkEnabled = false;
    bool storageEnabled = true;
    bool signedIn = false;
    bool statisticsAvailable = true;
};

struct MainMenuOption {
    std::uint32_t key = 0, help = 0, selectionBits = 0, objectGuid = 0;
    bool relayPress = false;
    bool disabled = false;
};

struct MainMenuEvent {
    std::uint32_t message = 0;
    std::uintptr_t first = 0;
    std::uint32_t second = 0, third = 0;
};

struct MainMenuTransition {
    std::string_view package;
    // The profile request preserves the existing MainMenuTransition flags.
    std::uint32_t flags = 0;
    bool profileRequired = false;
};

bool ReadNativeCareerCompletion(const std::filesystem::path& resourceRoot,
                               std::span<const std::uint8_t> profile,
                               unsigned& percent, std::string& error);

// Native owner of MainMenuScreen (0x00570600), IconScrollerMenu's message
// state (0x00587D30), and its item actions. Serialized FNG records remain
// external; this controller binds its options to the package's real images.
class MainMenuScreen {
public:
    bool BuildOptions(NativePackage& package, MainMenuContext context,
                      std::string& error);
    bool RefreshProfile(const std::filesystem::path& resourceRoot,
                        std::span<const std::uint8_t> profile, unsigned language,
                        std::string& error);
    // Shared IconScrollerMenu owner used by MainMenu_Sub's mode factory.
    // The caller owns item actions and consumes only real FNG completion.
    bool BindCatalogue(NativePackage& package, std::span<const MainMenuOption> options,
                       std::uint32_t title, std::string& error,
                       std::size_t initialSelection = 0);
    MainMenuEvent TakeCompletedAction();
    void QueuePackageEvent(std::uint32_t message) { Queue(message); }
    bool HandleMessage(MainMenuEvent event);
    bool HandleMessage(std::uint32_t message, std::uintptr_t first = 0,
                       std::uint32_t second = 0, std::uint32_t third = 0) {
        return HandleMessage({message, first, second, third});
    }
    void Update(float seconds);
    std::span<const MainMenuOption> Options() const { return options_; }
    std::size_t SelectedIndex() const { return selected_; }
    std::uint32_t SelectionBits() const { return selectionBits_; }
    bool InputLive() const { return inputLive_; }
    bool AllowsSound(std::uint32_t message) const {
        // IconScrollerMenu::FilterAction (573810) suppresses an unchanged
        // selection's authored left/right sound, including held edge input.
        return (message != 0x48122792u && message != 0x4ac5e165u) || selectionDirty_;
    }
    bool StatisticsVisible() const { return statisticsVisible_; }
    NativePackage* Package() const { return package_; }
    // Package script dispatch is owned by the FE frame. It returns animation
    // completion as 0xE1FDE1D1, just like the original message queue.
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    MainMenuTransition TakeTransition();

private:
    void ResetCatalogue(NativePackage& package, MainMenuContext context);
    bool AppendChoice(MainMenuOption choice, std::string& error);
    bool InitializeScroller(std::string& error);
    bool Select(std::size_t index);
    void Refresh();
    void Queue(std::uint32_t message, std::uintptr_t first = 0);
    void ApplyAction(MainMenuOption& option, MainMenuEvent event);
    void ReturnDestination();

    NativePackage* package_ = nullptr;
    MainMenuContext context_{};
    std::vector<MainMenuOption> options_;
    std::vector<MainMenuEvent> events_;
    std::size_t selected_ = 0;
    std::uint32_t selectionBits_ = 0;
    bool inputLive_ = false, statisticsVisible_ = false;
    MainMenuEvent pending_{};
    MainMenuTransition transition_{};
    MainMenuEvent completedAction_{};
    bool externalActions_ = false;
    bool selectionDirty_ = false;
    struct ScrollItem {
        std::uint32_t guid;
        float position, width, height;
    };
    std::vector<ScrollItem> items_;
    camera::CameraMotionCurve offset_{};
    float centre_ = 0, cross_ = 0, expansion_ = 11;
    bool expanding_ = false, collapsing_ = false;
};

} // namespace nfs::frontend::native
