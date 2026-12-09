#pragma once

#include "game/frontend/screens/native_main_menu_screen.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace nfs::frontend::native {

struct NativeProfileFile {
    std::string name;
    std::filesystem::path path;
    std::uintmax_t bytes = 0;
};

struct NativeStartupSettings {
    bool storageReadable = false;
    std::vector<NativeProfileFile> profiles;
};

// Scans the same saves/<name>/<name> location as
// i686. Profile entries have a valid MC02 container header; discovery alone
// does not load a profile or publish a signed-in user. No files are written.
bool ReadNativeStartupSettings(const std::filesystem::path& executableDirectory,
                               NativeStartupSettings& settings, std::string& error);

// BootFlowManager (0x0058E9C0, 0x0057DBB0) owns these real packages.
// Resource loading, movie playback and storage scans report completion to
// this owner; presenting a package alone never completes those operations.
class NativeStartupFlow {
public:
    void Begin(bool widescreen = true);
    std::string_view CurrentPackage() const;
    bool BindPackage(NativePackage& package, std::string& error);
    bool HandleMessage(MainMenuEvent event);
    // 65D9E0 / 65C2E0: exact PC character suffixes, active only on splash.
    // Return the number of accepted entries, including repeated sound4.
    unsigned Text(std::string_view text);
    bool EasterEggActive(unsigned action) const;
    std::optional<unsigned> TakeNotice();
    // 56F0C0 updates the real serialized career flags after profile loading.
    bool ApplyProfileCodes(std::span<std::uint8_t> profile,std::string& error) const;
    MainMenuTransition TakeTransition();
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    bool AtMainMenu() const { return stage_ == packages_.size() - 1; }
    bool IsMovie() const { return stage_ >= 1 && stage_ <= 3; }
    bool StoragePending() const { return storagePending_; }
    // SplashScreen::SelectResponse (0x0057DCE0) rejects package responses
    // until Notify receives the authored ready message (0x35F8620B).
    bool AllowsInput() const { return stage_ != 4 || canContinue_; }
    // MovieScreen::Notify (0x0057DDA0) gates user skip independently of EOF.
    void SetMovieSkippable(bool ready) { movieSkippable_ = ready; }
    // Call only after the actual read-only storage operation has finished.
    // A failed scan keeps the real MC package active for its error handling.
    bool CompleteStorageScan(bool success);

private:
    bool Advance();
    void Queue(std::uint32_t message);
    void ConfigureSplash();

    std::array<std::string_view, 7> packages_{};
    std::size_t stage_ = 0;
    NativePackage* package_ = nullptr;
    bool canContinue_ = false;
    bool movieSkippable_ = false;
    bool storagePending_ = false;
    bool storageComplete_ = false;
    std::array<unsigned char,32> typed_{};
    unsigned typedWritten_=0;
    std::array<bool,2> codeActive_{};
    std::vector<unsigned> notices_;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
};

} // namespace nfs::frontend::native
