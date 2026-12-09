#pragma once
#include <cstdint>
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::world {struct WorldQueryScene;}

namespace nfs::nis {
struct NativeActivityActorFrame {
    std::string name;
    // Authored scene coordinates (Z up), before Matrix4::ChangeSceneBasis.
    float scale[3]{1,1,1};
    float rotation[4]{0,0,0,1};
    float position[3]{};
    std::array<float,16> worldTransform{};
};
// Synchronous simulation boundaries, independent of GPU presentation.
struct NativeActivitySceneTasks {
    std::function<void(float)> begin;
    // One callback per scheduled task; publish=false on Begin/finished/named
    // tasks. Paused UpdateCars publishes with poseStep=0, without advancing time.
    std::function<bool(std::span<const NativeActivityActorFrame>,float poseStep,bool publish)> cars;
    // SetAnimating686410 selects the owner used by this real task.
    std::function<void(bool)> animating;
};
struct NativeActivityScenePlacement {
    std::array<float,16> origin{};
    std::array<float,16> followedCar{};
    const world::WorldQueryScene* collision{};
    // Optional trace output. The playback owner keeps it alive for the scene.
    std::array<float,16>* unplacedViewTrace=nullptr;
};
struct NativeActivityCameraFrame {
    float eye[3]{}, look[3]{}, roll{};
    unsigned short fieldOfView{};
    unsigned cut{};
    unsigned overlay{};
    float timeScale=1.f,stepScale=1.f;
    // KeepEyeClear changes the prepared view while the source eye/aim stay
    // separate, exactly as NISCameraMover::Frame+84/+100/+180.
    std::array<float,16> authoredView{};
    bool hasAuthoredView=false;
    bool accumulationReset=false;
};
struct NativeActivityCharacterFrame {
    unsigned key{};
    unsigned modelKey{};
    unsigned skeletonKey{};
    std::array<float, 16> worldTransform{};
    std::vector<std::array<float, 16>> matrices;
};
struct NativeActivitySceneFrame {

    std::uint64_t serial{};
    float sceneTime{};
    NativeActivityCameraFrame camera;
    std::vector<NativeActivityActorFrame> actors;
    std::vector<NativeActivityCharacterFrame> characters;
    bool terminal{};
    // Begin6F5750 has resumed the ordinary animation and its audio owner.
    bool playbackStarted{};
    // ReleaseSceneCars450940 clears placementCount before its final pose.
    bool resetActorPlacement{};
    // Valid only while this submitted frame awaits Presented().
    std::optional<unsigned> fadeScreenScript;
};
// Owns the resource-backed scene, quantised car channels and its ICE track.
// The presentation owner acknowledges each submitted frame. Ordinary activity
// completion belongs to OnTask; named ICE completion acknowledges its terminal
// frame. Event collection remains separate from either publication.
class NativeActivityScene {
public:
    NativeActivityScene();
    ~NativeActivityScene();
    NativeActivityScene(NativeActivityScene&&) noexcept;
    NativeActivityScene& operator=(NativeActivityScene&&) noexcept;
    bool Load(const std::filesystem::path& dataRoot,
              std::span<const std::uint8_t> directoryBundle,
              std::string_view sceneName,std::string& error,
              const NativeActivityScenePlacement* placement=nullptr);
    // ICE kind3 camera playback has no animation scene or car pose channels.
    // It follows the live car and completes from the selected resource row.
    bool LoadNamedCameraPlayback(std::span<const std::uint8_t> directoryBundle,
        std::string_view group,std::string_view name,
        const NativeActivityScenePlacement&,std::string& error);
    bool LoadNamedCameraPlayback(const std::filesystem::path& dataRoot,
        std::string_view group,std::string_view name,
        const NativeActivityScenePlacement&,std::string& error);
    bool StartNamedCameraPlayback(std::string& error,bool useWallClock=false);
    bool Advance(float step,std::string& error,bool screenFaded=false,unsigned taskSteps=1,
                 const NativeActivitySceneTasks& tasks={});
    bool Skip(int activityKind,unsigned retailSkipMovies=0,
              const std::function<void()>& stopPlayback={});
    const NativeActivitySceneFrame* Frame() const;
    std::span<const NativeActivityCharacterFrame> Characters() const;
    bool Presented(std::uint64_t serial,std::string& error);
    bool Finished() const;
    unsigned CameraTrackChoice() const;
    int Mode() const;
    // ICE SetPlaybackNames46E2D0 clears permission for a named track;
    // NISCameraMover482EC0 restores it when the rounded progress reaches1.
    bool MotionBlurAllowed() const;
    bool RefreshFollowedCar(const float* authoredTransform,std::string& error,
                            const float* authoredAcceleration=nullptr,bool cameraInTunnel=false);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
