#pragma once
#include "game/nis/native_activity_scene.h"
#include "game/race/database/native_quick_race_catalog.h"
#include "game/race/routes/native_race_route.h"
#include <memory>
#include <functional>

namespace nfs::platform::frontend {class Window;}
namespace nfs::frontend::native {class NativePlayerCarCatalog;}
namespace nfs::render {class NativeRaceWorld;class TextureArchive;}
namespace nfs::car {class NativeDrivingVehicle;class NativeRaceCarRenderer;}
namespace nfs::nis {
struct NativeActivityCarBinding {
    std::string name;
    car::NativeDrivingVehicle* vehicle{};
    car::NativeRaceCarRenderer* renderer{};
};
// Uses the live race's resident city and reflection/HDR resources. The scene
// owns presentation time; ordinary driving simulation is suspended by FE.
bool ReadNativeArrestScene(const std::filesystem::path& root, float heat,
                          std::string& scene, std::string& error);
// The presentation owner supplies the live ScreenIsUp569BB0 state and
// consumes commands synchronously before drawing that frame's overlay.
struct NativeActivitySceneFade {
    bool screenIsUp=false;
    std::function<bool(unsigned)> command;
};
// Existing Scheduler collection and event drain, on real task boundaries.
struct NativeActivitySceneTaskEvents {
    std::function<void()> collect;
    std::function<bool()> drain;
};
class NativeActivitySceneRenderer {

public:
    NativeActivitySceneRenderer();
    ~NativeActivitySceneRenderer();
    bool Load(const std::filesystem::path& root,const race::native::NativeQuickRaceEvent&,
              const frontend::native::NativePlayerCarCatalog&,std::string_view scene,std::string& error);
    bool LoadStartup(const std::filesystem::path& root,std::string_view scene,
              std::span<const NativeActivityCarBinding>,render::NativeRaceWorld&,std::string& error,
              const race::native::NativeRacePose* marker=nullptr);
    bool LoadArrest(const std::filesystem::path& root, std::string_view scene,
              std::span<const NativeActivityCarBinding>, render::NativeRaceWorld&, std::string& error);
    bool LoadEnding(const std::filesystem::path& root,std::string_view scene,
              const race::native::NativeRacePose&,std::span<const NativeActivityCarBinding>,
              render::NativeRaceWorld&,std::string& error);
    bool Render(platform::frontend::Window&,render::NativeRaceWorld&,render::TextureArchive&,
                unsigned milliseconds,std::string& error,
                const std::function<bool(unsigned)>& overlay = {},
                const NativeActivitySceneFade* fade = nullptr,
                const std::function<void(float)>& scriptedTasks={},
                const NativeActivitySceneTaskEvents* events=nullptr);
    bool Finished() const;
    bool SkipStartup(unsigned retailSkipMovies=0);
    const NativeActivitySceneFrame* PresentedFrame() const;
    unsigned CameraTrackChoice() const;
    void SetVolume(float);
private:
    bool LoadPlaced(const std::filesystem::path& root, std::string_view scene,
        std::span<const NativeActivityCarBinding>, render::NativeRaceWorld&, std::string& error, bool arrest,
        const race::native::NativeRacePose* marker=nullptr,bool resolveStartupCandidate=false);
    struct State;
    std::unique_ptr<State> state_;
};
}
