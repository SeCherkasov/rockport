#pragma once

#include "game/race/session/native_career_milestones.h"
#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/map/native_track_map.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/race/session/native_race_launch.h"
#include "game/race/session/native_career_rival.h"

namespace nfs::frontend::native {
class NativePackageRegistry;
// RapSheetMain 551070/55A4D0 and SafehouseRaceSheet 547730/551530.
// Owns ordinary events and the resource-defined Sonny rival challenge.
class NativeCareerPages {
public:
    static bool Matches(std::string_view);
    bool Bind(NativePackage&,const race::native::NativeQuickRaceCatalog&,
              std::span<const race::native::NativeRaceScore>,std::span<const std::uint8_t> profile,
              race::native::NativeRaceLaunch&,const NativeTextResources&,
              const render::TextureArchive&,const std::filesystem::path&,std::string&);
    bool BindMap(const NativeTrackMapFrame&,render::TextureArchive&,
                 const std::filesystem::path&,std::string&);
    bool HandleMessage(MainMenuEvent);
    bool TakeTipsRequest();
    bool OpenTips(NativePackageRegistry&,std::string& error);
    NativePackage* TipsPackage() { return tipsActive_?&tipsPackage_:nullptr; }
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    bool ApplyBountySpawn(race::native::NativeRaceLaunch&,std::string&) const;
    void ResumeAfterTutorial(NativeCareerEntry entry) {
        if(entry!=NativeCareerEntry::None)transition_={"",1u,1,-1,entry};
    }
    bool BrowsingBio() const { return browsingBio_; }
    bool RivalBio() const { return bio_; }
    bool RegionUnlock() const { return regionUnlock_; }
    unsigned MilestonePrompt() const { return milestones_[selected_].speedTrap?0xbf1dcd38u:0xa5a8409au; }
    unsigned SelectedMilestone() const { return milestones_.empty()?0:milestones_[selected_].key; }
    std::vector<std::uint32_t> ChallengeRowEvents() const;
    bool ChallengeAvailable() const { return rivalChallenge_.available; }
    bool ChallengeLocked() const;
    std::uint32_t ChallengeStateEvent() const;
    bool RivalChallenge() const { return challenge_; }
    bool RivalMarkers() const { return markers_; }
    bool BindRivalRewards(std::vector<race::native::NativeRivalReward>&,std::string& error);
    unsigned SelectedReward() const { return unsigned(selected_); }
    bool RaceSheet() const { return sheet_; }
    bool UsesAuthoredNavigation(std::uint32_t message) const {
        if(!package_ || tipsActive_ || bio_ || regionUnlock_ || challenge_ || markers_)return false;
        if(lastOverview_)return message==0x9120409eu || message==0xb5971bf1u || tier_<15;
        const auto count=sheet_?races_.size():milestonePage_?milestones_.size():bountySpawns_.size();
        if(message==0x9120409eu)return selected_%3!=0;
        if(message==0xb5971bf1u)return selected_%3<2 && selected_+1<count;
        if(message==0x911c0a4bu)return selected_>=3;
        return selected_+3<count;
    }
    bool AllowsSound(std::uint32_t message) const {
        return !lastOverview_ || menu_.AllowsSound(message);
    }
    unsigned Rival() const { return rival_; }
    void ResetRival() { rival_=0; lastOverview_=false; }
    const std::string& Error() const { return error_; }
    std::span<const MainMenuEvent> PendingEvents() const;
    void ClearEvents();
    NativeQuickRaceTransition TakeTransition();
private:
    bool LoadBin();
    void Label(NativePackage&,unsigned widget,unsigned language,std::string_view value={}) const;
    void Number(NativePackage&,unsigned widget,unsigned value) const;
    void Publish();
    void PublishRank(NativePackage&) const;
    void PublishOverview();
    void PublishSheet();
    void PublishSelectionCursor();
    void PublishMilestones();
    void PublishBounty();
    bool SelectPlacementMap(std::string&);
    void TipsInput(MainMenuEvent);
    void DrainTips();
    void PublishChallenge();
    void PublishRewards();
    void Select(std::size_t);
    NativePackage* package_=nullptr;
    const race::native::NativeQuickRaceCatalog* catalog_=nullptr;
    const NativeTextResources* text_=nullptr;
    const render::TextureArchive* textures_=nullptr;
    race::native::NativeRaceLaunch* launch_=nullptr;
    std::filesystem::path root_;
    attrib::NativeAttributeAccess attributes_;
    const attrib::NativeAttributeImage::Collection* bin_=nullptr;
    std::vector<race::native::NativeQuickRaceEvent> races_;
    std::vector<race::native::NativeRaceScore> scores_;
    MainMenuScreen menu_;
    NativeTrackMap map_;
    bool regionUnlock_=false;
    bool bio_=false,sheet_=false,challenge_=false,markers_=false,mapReady_=false,metric_=false;
    bool bountyPage_=false,browsingBio_=false,lastOverview_=false;
    std::vector<unsigned> bountySpawns_;
    bool milestonePage_=false;
    std::vector<race::native::NativeCareerMilestone> milestones_;
    race::native::NativeRivalChallenge rivalChallenge_;
    std::vector<std::uint8_t> profile_;
    std::vector<race::native::NativeRivalReward>* rewards_=nullptr;
    std::array<race::native::NativeCareerBinProgress,16> binProgress_{};
    unsigned rival_=0,tier_=15,cash_=0,bounty_=0;
    std::size_t selected_=0,first_=0;
    NativeQuickRaceTransition transition_{};
    NativePackage tipsPackage_;
    FrontendEvents tipsEvents_;
    bool tipsRequested_=false,tipsActive_=false,tipsClosing_=false;
    std::string error_;
};
}
