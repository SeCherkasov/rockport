#pragma once

#include "game/frontend/map/map_numeric.h"
#include "game/frontend/packages/native_package.h"
#include "game/race/routes/native_race_route.h"
#include "game/render/resources/texture_archive.h"

namespace nfs::frontend::native {

// World descriptor published by 7228B0 and selected by 722840 (code 2000).
struct NativeTrackMapFrame {
    float originX = 0, originY = 0, span = 0;
    bool Register(std::span<const std::uint8_t> payload, std::string& error);
};

// UITrackMapStreamer resource binding around the accepted 510B00 numeric
// transform. It publishes authored image pixels and real FNG UV slots.
class NativeTrackMap final : private TrackMapBounds {
public:
    bool Bind(NativePackage&, const NativeTrackMapFrame&,
              render::TextureArchive&, const std::filesystem::path& root,
              std::string& error);
    bool Select(const race::native::NativeQuickRaceEvent*, std::string& error);
    bool SelectPlacement(const race::native::NativeRacePose&,std::string& error);
    void Update(float seconds);
private:
    void Read(float* low, float* high) override;
    NativePackage* package_ = nullptr;
    NativeObject* image_ = nullptr;
    render::TextureArchive* textures_ = nullptr;
    NativeTrackMapFrame frame_{};
    std::filesystem::path root_;
    TrackMapTransform transform_{};
    MapArt art_{};
    float low_[2]{}, high_[2]{};
};

void SetMapHeading(NativeObject&,float degrees);
} // namespace nfs::frontend::native
