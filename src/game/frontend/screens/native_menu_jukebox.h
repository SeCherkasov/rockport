#pragma once
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/audio/music/native_menu_music.h"
#include <array>
#include <optional>
namespace nfs::audio { class NativeFrontendSound; }
namespace nfs::frontend::native {
class NativeTextResources;
// Native UIEATraxScreen (571B60): four authored display rows, a saved playlist
// snapshot, live playability/order changes, preview and discard confirmation.
class NativeMenuJukebox {
public:
    void SetNavigationSound(audio::NativeFrontendSound* sound) { navigationSound_=sound; }
    static bool Matches(std::string_view);
    bool BindPackage(NativePackage&,const NativeTextResources&,
        std::span<const audio::MenuMusicTrack> roster,std::span<const std::uint8_t> profile,
        std::string& error);
    bool HandleMessage(MainMenuEvent);
    void Update(float);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    std::optional<unsigned> TakePreviewRequest();
    bool DiscardPromptRequested();
    void ConfirmDiscard();
    bool Dirty() const;
    bool WriteProfile(std::span<std::uint8_t>,std::string& error) const;
    // Pass this live image to PumpLicensed while the jukebox is active.
    std::span<const std::uint8_t> PlaylistProfile() const {return edited_;}
    std::span<const MainMenuEvent> PendingEvents() const {return events_;}
    void ClearEvents(){events_.clear();}
    MainMenuTransition TakeTransition();
    std::size_t SelectedIndex() const {return selected_;}
    bool Reordering() const {return reordering_;}
private:
    void Publish();
    void Select(std::size_t);
    void Move(int direction);
    void CommitRows();
    void Close();
    void Label(unsigned hash,std::string_view value,unsigned language=0xffffffffu);
    NativePackage* package_=nullptr;
    audio::NativeFrontendSound* navigationSound_=nullptr;
    const NativeTextResources* text_=nullptr;
    std::span<const audio::MenuMusicTrack> roster_;
    std::vector<std::uint8_t> edited_,original_;
    std::vector<std::array<std::uint8_t,8>> rows_;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
    std::optional<unsigned> preview_;
    std::size_t selected_=0,first_=0;
    std::uint32_t cursor_=0;
    bool reordering_=false,discardPrompt_=false,closing_=false;
};
}
