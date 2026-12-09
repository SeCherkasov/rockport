#pragma once

#include "game/frontend/packages/native_package_registry.h"
#include "game/render/resources/solid_archive.h"

#include <array>
#include <filesystem>
#include <memory>

namespace nfs::camera { struct DampedPoseCameraMover; }

namespace nfs::frontend::native {
struct NativePlayerCarRide;

struct NativeGarageCamera {
    std::uint32_t selectedKey = 0, baseKey = 0;
    // Original frontend collection base. This is the external 0x5c-byte
    // GarageCameraRecord, not a guessed Cartesian eye/target pair.
    std::array<std::uint8_t, 0x5c> record{};
    std::uint32_t WordAt(std::size_t offset) const;
    float FloatAt(std::size_t offset) const;
    // Preserves the live pose while seeding the original damped transition.
    void Seed(camera::DampedPoseCameraMover& mover) const;
    void Store(camera::DampedPoseCameraMover& mover) const;
};

class NativeFrontendBackground final {
public:
    NativeFrontendBackground();
    ~NativeFrontendBackground();
    NativeFrontendBackground(const NativeFrontendBackground&) = delete;
    NativeFrontendBackground& operator=(const NativeFrontendBackground&) = delete;

    // FrontendStartup::Initialize (54EA80) selects garage type 1. The
    // external DEFAULT frontend collection selects the initial vehicle.
    bool Load(const std::filesystem::path& dataRoot,
              NativePackageRegistry& packages, std::string& error);
    bool SetGarageType(unsigned type, std::string& error, unsigned modeFlags=0);
    bool SelectScreen(std::string_view package, std::string& error,unsigned modeFlags=0);
    bool SelectCar(const NativePlayerCarRide&, std::string& error);
    void Notify(std::uint32_t message);
    bool VisibleFor(std::string_view package) const;
    unsigned GarageType() const { return garageType_; }
    NativePackage* Overlay() const { return overlay_; }
    const NativeGarageCamera& Camera() const { return camera_; }
    const NativeGarageCamera& EntryCamera() const { return entryCamera_; }
    const NativeGarageCamera& FinalCamera() const { return finalCamera_; }
    std::uint32_t CameraActivation() const { return cameraActivation_; }
    bool CameraCollectionBlocked() const { return posesPending_; }
    std::uint32_t CarCollectionKey() const { return carCollectionKey_; }
    std::string_view CarResourceName() const { return carName_; }
    const std::filesystem::path& PlatformPath() const { return platformPath_; }
    const std::filesystem::path& CarGeometryPath() const { return carGeometryPath_; }
    const std::filesystem::path& CarTexturePath() const { return carTexturePath_; }
    const render::SolidArchive& Platform() const { return platform_; }
    const render::SolidArchive& Car() const { return car_; }

private:
    struct Attributes;
    std::unique_ptr<Attributes> attributes_;
    std::filesystem::path root_, platformPath_, carGeometryPath_, carTexturePath_;
    unsigned garageType_ = 0;
    std::uint32_t carCollectionKey_ = 0;
    std::string carName_;
    NativePackage* overlay_ = nullptr;
    NativeGarageCamera camera_;
    NativeGarageCamera entryCamera_, finalCamera_;
    std::uint32_t cameraActivation_ = 0;
    bool posesPending_ = false;
    render::SolidArchive platform_, car_;
};

} // namespace nfs::frontend::native
