#pragma once
#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/packages/native_package.h"
#include <array>
#include <span>
#include <utility>

namespace nfs::audio { class NativeFrontendSound; }

namespace nfs::frontend::native {
class NativeTextResources;
struct NativeRaceSettings {
    // LevelSettings::Initialize 56D5E0, including the two music gains.
    std::array<float,7> audioGains{1,1,.8f,.8f,1,1,1};
    bool gauges=true,raceInformation=true,lapInformation=true,score=true,leaderboard=true;
    unsigned camera=2;
    std::uint8_t splitTime=0;
    std::array<unsigned,3> audioModes{1,1,1};
    bool manualTransmission=false,stabilityControl=false;
    bool metric=false;
    // Gameplay toggles followed by the free-roam and racing map modes.
    std::array<std::uint8_t,6> gameplay{1,1,1,1,0,1};
    bool operator==(const NativeRaceSettings&) const = default;
};
class NativeRaceOptions {
public:
    static constexpr unsigned ExtendedCategory = 5;
    void SetNavigationSound(audio::NativeFrontendSound* sound) { navigationSound_=sound; }
    bool BindPackage(NativePackage&,const NativeTextResources&,std::string& error);
    void UnbindPackage() {package_=nullptr;}
    void Open();
    // Frontend settings opens a single page; Back returns to its icon menu.
    void OpenPage(unsigned category,bool paused=false);
    void SetPauseContext(int type,bool primaryAllowed){raceType_=type;primaryAllowed_=primaryAllowed;}
    void RefreshPage() {if(directPage_)Publish();}
    bool WriteProfileOptions(std::span<std::uint8_t>, unsigned player, std::string& error) const;
    // Returns true when the caller should leave the options screen.
    bool Input(MainMenuEvent);
    const NativeRaceSettings& Settings() const {return settings_;}
    void SetSettings(const NativeRaceSettings& value) {settings_=value;Publish();}
    void SetCameraModes(unsigned mask) {cameraModes_=mask&0x7fu;}
    // Runtime UserProfile coordinates: LevelSettings +4C, players +80/+94.
    bool ReadStoredOptions(std::span<const std::uint8_t>,unsigned player,std::string& error);
    // Serialized UserProfile image (NativeProfileImage::bytes), without MC02.
    // An empty image uses UserProfile::Default's options.
    bool ReadProfileOptions(std::span<const std::uint8_t>,unsigned player,std::string& error,bool defaultMetric=false);
    bool TakeSettingsChanged();
    bool TakeVideoConfirmationRequest(){return std::exchange(videoConfirmation_,false);}
    bool ResolveVideoConfirmation(bool keep);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
private:
    bool PublishSlider(unsigned row,unsigned first,float fraction);
    void Publish();
    unsigned RowCount() const;
    unsigned GameplayRow(unsigned row) const { return pausedPage_?(primaryAllowed_?(row==0?0:row+1):row+2):row+unsigned(!signedIn_); }
    unsigned PlayerRow(unsigned row) const;
    void Change(int direction);
    void Defaults();
    NativePackage* package_=nullptr;
    audio::NativeFrontendSound* navigationSound_=nullptr;
    const NativeTextResources* text_=nullptr;
    NativeRaceSettings settings_;
    unsigned category_=0,row_=0,first_=0;
    unsigned videoSection_=0;
    int raceType_=-1;
    bool pausedPage_=false,primaryAllowed_=false,videoConfirmation_=false;
    unsigned cameraModes_=0x7f;
    std::array<float,8> anchors_{};
    std::array<std::array<unsigned,4>,9> sliderColours_{};
    float cursorY_=0;
    bool defaultMetric_=false,signedIn_=false,editing_=false,changed_=false,directPage_=false;
};
}
