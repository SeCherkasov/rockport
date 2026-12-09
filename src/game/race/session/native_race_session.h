#pragma once

#include "game/frontend/screens/native_race_screens.h"
#include "game/race/session/native_race_launch.h"
#include "game/render/lighting/native_sky_phase.h"
#include "game/race/session/native_race_completion.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/race/session/native_career_scripted_exit.h"
#include "game/race/session/native_safehouse_zones.h"
#include <functional>
#include <memory>

namespace nfs::platform::frontend { class Window; }
namespace nfs::audio { class NativeMenuMusic; class NativePoliceDispatch; }
namespace nfs::nis { class NativeActivitySceneRenderer; }
namespace nfs::race::native {
struct NativeCareerMilestone;

// Owns one local race, from the selected event through its results screen.
// The frontend retains the window, package registry, language and textures.
class NativeRaceSession final {
public:
    NativeRaceSession();
    ~NativeRaceSession();
    bool Start(platform::frontend::Window&, const std::filesystem::path&,
               const NativeRaceLaunch&, const frontend::native::NativePlayerCarCatalog&,
               frontend::native::NativePackageRegistry&, frontend::native::NativeTextResources&,
               render::TextureArchive&, std::string& error,
               const std::function<bool()>& loadingFrame = {},std::string playerName = {},
               audio::NativePoliceDispatch* speech = nullptr);
    render::NativeSkyPhase SkyPhase() const;
    void SetSkyPhase(render::NativeSkyPhase);
    bool DismissWorldFade(std::string& error);
    bool ApplyProfileOptions(std::span<const std::uint8_t> profile,unsigned player,std::string& error,bool defaultMetric=false);
    bool PumpSpeedCameraSave(std::span<const std::uint8_t> profile,std::vector<std::uint8_t>& updated,std::string& error);
    bool PublishOpponentFinishRating(std::vector<std::uint8_t>& profile,std::string& error);
    bool PublishChangedOptions(std::span<std::uint8_t> profile,std::string& error,bool* bindingsChanged=nullptr);
    frontend::native::NativeMenuControls* Controls();
    std::span<const std::uint8_t> ControlProfile()const;
    void Input(frontend::native::MainMenuEvent);
    bool PumpCareerSms(std::span<const std::uint8_t>,std::vector<std::uint8_t>& updated,std::string& error);
    bool PumpPerformanceTuning(std::span<const std::uint8_t>,std::vector<std::uint8_t>& updated,std::string& error);
    void Pointer(int x,int y,bool accept);
    bool Frame(platform::frontend::Window&, unsigned milliseconds, std::string& error);
    bool FrameWithOverlay(platform::frontend::Window&,unsigned milliseconds,std::string& error,
                          const frontend::native::NativePackage* overlay);
    bool RenderActivityScene(platform::frontend::Window&,nis::NativeActivitySceneRenderer&,
                             unsigned milliseconds,std::string& error);
    // Keep consuming completed-frame wall publications while this scene is idle.
    void ConsumeInactiveFrameClock();
    bool ReturnRequested() const;
    bool NoPostRaceScreen() const;
    std::optional<float> LicensedMusicGain() const;
    bool PumpMusic(audio::NativeMenuMusic&,std::span<const std::uint8_t> profile,std::string& error);
    bool TakePursuitOutcome(ai::NativePursuitSnapshot& outcome);
    bool TakeAbandonedRacePursuit(ai::NativePursuitSnapshot& outcome);
    std::optional<NativeRaceLaunch> TakeFreeRoamTransition();
    bool TakeTollboothTutorialRequest();
    bool ShowPursuitRewards(const ai::NativePursuitSnapshot&,
        std::span<const NativeCareerMilestone> awarded,std::span<const NativeCareerMilestone> milestones,
        std::string& error);

    bool TakeFirstSafehouseArrival(std::uint32_t& respawnKey);
    const NativeRacePose* FirstSafehouseTarget() const;
    std::span<const NativeSafehouseZone> OrdinarySafehouses() const;
    bool OrdinarySafehouseMarkersVisible() const;
    bool TakeSafehouseArrival(unsigned& respawnKey);
    bool HasScriptedExit() const;
    NativeCareerScriptedExitEvents TakeScriptedExitEvents();
    bool MarkScriptedExitProfile(std::span<const std::uint8_t> profile,
                                 std::vector<std::uint8_t>& output,std::string& error) const;
    void ScriptedExitFlowReadyForOutro();
    std::string CareerIntroMovie() const;
    void InGameMovieFinished(std::string_view movie);
    std::optional<NativeRaceCompletion> TakeCompletion();
    bool TakeChallengePartsAward();
    void SaveFailed();
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
