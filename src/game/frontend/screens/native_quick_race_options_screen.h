#pragma once

#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/race/session/native_race_launch.h"

namespace nfs::frontend::native {

// RaceModeScreen 570BA0 / 7BF6C0 and its local Quick Race rows 7AC8B0..
// 7AD310. Editing publishes the launch snapshot; acceptance opens car select.
class NativeQuickRaceOptionsScreen {
public:
    enum class Setting { Laps, Traffic, Opponents, Difficulty, CatchUp };
    struct Row { Setting setting; bool enabled = true; };
    bool BindPackage(NativePackage&, race::native::NativeRaceLaunch&,
                     std::uint32_t selectionFlags, const NativeTextResources&,
                     std::string& error);
    bool HandleMessage(MainMenuEvent);
    void UpdateControls();
    std::span<const Row> Rows() const { return rows_; }
    std::size_t SelectedIndex() const { return selected_; }
    bool InputLive() const { return package_ && !accepting_; }
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    NativeQuickRaceTransition TakeTransition();
    // The session can map child hits onto real row text GUIDs.
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
private:
    void Publish();
    void Change(int direction);
    void Select(int direction);
    void Defaults();
    NativePackage* package_ = nullptr;
    race::native::NativeRaceLaunch* launch_ = nullptr;
    const NativeTextResources* text_ = nullptr;
    std::uint32_t selectionFlags_ = 0;
    std::vector<Row> rows_;
    std::vector<MainMenuEvent> events_;
    std::size_t selected_ = 0;
    std::array<float,8> anchors_{};
    NativeQuickRaceTransition transition_{};
    bool accepting_ = false;
};
}
