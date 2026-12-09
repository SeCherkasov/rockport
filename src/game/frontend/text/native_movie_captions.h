#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace nfs::frontend::native {
class NativePackage;
class FrontendEvents;
class NativeTextResources;

// The FE SubTitler's plain captions are separate from the video codec's timeline.
class NativeMovieCaptions {
public:
    bool Open(const std::filesystem::path& file, NativePackage& package, FrontendEvents* tutorialEvents = nullptr);
    void Update(double playbackSeconds, const NativeTextResources& language);
    bool Active() const { return package_ != nullptr; }

private:
    struct Cue { std::uint16_t tenths; std::uint32_t text; };
    NativePackage* package_ = nullptr;
    FrontendEvents* tutorialEvents_ = nullptr;
    std::vector<Cue> cues_;
    std::size_t next_ = 0;
};
}
