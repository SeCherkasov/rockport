#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace nfs::platform::frontend { class Window; }

namespace nfs::video {

// Native presentation of decoded retail movie frames. The screen flow owns
// movie selection and skip eligibility; it advances only after Finished().
class NativeMoviePlayer final {
public:
    NativeMoviePlayer();
    ~NativeMoviePlayer();
    NativeMoviePlayer(const NativeMoviePlayer&) = delete;
    NativeMoviePlayer& operator=(const NativeMoviePlayer&) = delete;

    bool Open(const std::filesystem::path& path, std::string& error);
    bool Pump(platform::frontend::Window& window, unsigned elapsedMs,
              std::string& error);
    // Called between Window::Begin and Window::End, after Pump.
    void* CurrentImage() const;
    void FrameDrawn();
    void Skip();
    void Close();
    bool Finished() const;
    double PlaybackSeconds() const;
    std::uint64_t PresentedFrames() const;
    std::uint64_t SubmittedAudioFrames() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace nfs::video
