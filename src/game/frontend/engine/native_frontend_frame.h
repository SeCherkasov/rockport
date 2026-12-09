#pragma once

#include <cstdint>
#include <functional>
#include <vector>

namespace nfs::platform::frontend { class Window; }
namespace nfs::video { class NativeMoviePlayer; }
namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {
class NativePackage;
class NativeTextResources;

struct FrameStatistics {
    unsigned images = 0, textFields = 0, missingTextures = 0, missingFonts = 0;
};

// Draws the package's current object/track state using the game's FE material,
// glyph run, and native renderer. No menu layout or labels are manufactured.
class FrontendFrame {
public:
    bool Render(platform::frontend::Window&, const NativePackage&,
                render::TextureArchive&, NativeTextResources&,
                video::NativeMoviePlayer* movie = nullptr, bool showCaptions = false,
                render::TextureArchive* supplementalTextures = nullptr,
                bool xboxSafeArea = false,render::TextureArchive* overrideTextures = nullptr);
    std::uint32_t HitTest(int x, int y,
        const std::function<bool(std::uint32_t)>& accepts = {}) const;
    const FrameStatistics& Statistics() const { return statistics_; }
private:
    struct Bounds { std::uint32_t guid; float left, top, right, bottom; };
    std::vector<Bounds> bounds_;
    FrameStatistics statistics_;
};
} // namespace nfs::frontend::native
