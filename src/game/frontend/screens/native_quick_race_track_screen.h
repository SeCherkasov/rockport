#pragma once

#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/map/native_track_map.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/race/session/native_race_launch.h"

namespace nfs::frontend::native {

// UIQRTrackSelect: constructor 7C1410, notifications 7C1490. Owns the
// filtered race list, while the launch snapshot outlives every FNG package.
// The same FNG controls can browse the career sheet's ordinary bin events.
class NativeQuickRaceTrackScreen {
public:
    bool BindPackage(NativePackage&, const race::native::NativeQuickRaceCatalog&,
                     race::native::NativeQuickRaceFilter,
                     std::span<const race::native::NativeRaceScore>,
                     race::native::NativeRaceLaunch&, std::uint32_t selectionFlags,
                     const NativeTextResources&, bool metric, std::string& error);
    bool BindCareerPackage(NativePackage&,const race::native::NativeQuickRaceCatalog&,
                     unsigned tier,std::span<const race::native::NativeRaceScore>,
                     race::native::NativeRaceLaunch&,std::uint32_t selectionFlags,
                     const NativeTextResources&,bool metric,std::string& error);
    bool HandleMessage(MainMenuEvent);
    bool BindMap(const NativeTrackMapFrame&, render::TextureArchive&,
                 const std::filesystem::path& root, std::string& error);
    void Update(float seconds) { if (mapReady_) map_.Update(seconds); }
    const std::string& Error() const { return mapError_; }
    std::span<const race::native::NativeQuickRaceEvent> Tracks() const { return tracks_; }
    const race::native::NativeQuickRaceEvent* SelectedEvent() const;
    bool AllowsNavigation() const { return !accepting_ && tracks_.size()>1; }
    int Region() const { return filter_.region; }
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    NativeQuickRaceTransition TakeTransition();

private:
    void Rebuild();
    void Step(int direction);
    void Publish();
    NativePackage* package_ = nullptr;
    const race::native::NativeQuickRaceCatalog* catalog_ = nullptr;
    const NativeTextResources* text_ = nullptr;
    race::native::NativeRaceLaunch* launch_ = nullptr;
    race::native::NativeQuickRaceFilter filter_{};
    std::vector<race::native::NativeRaceScore> scores_;
    std::vector<race::native::NativeQuickRaceEvent> tracks_;
    std::vector<MainMenuEvent> events_;
    std::size_t selected_ = 0;
    std::uint32_t selectionFlags_ = 0;
    std::uint32_t timeCaption_ = 0;
    NativeQuickRaceTransition transition_{};
    bool metric_ = false, accepting_ = false, career_ = false;
    unsigned careerTier_ = 0;
    NativeTrackMap map_;
    bool mapReady_ = false;
    std::string mapError_;
};

} // namespace nfs::frontend::native
