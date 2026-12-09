#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace nfs::video {

enum class MovieEventKind { Video, Audio };
enum class MovieDecodeResult { Event, EndOfStream, Error };

struct DecodedMovieVideo {
    unsigned width = 0, height = 0, stride = 0;
    std::vector<std::uint8_t> bgra;
    double ptsSeconds = 0, durationSeconds = 0;
};
struct DecodedMovieAudio {
    unsigned sampleRate = 0, channels = 0;
    std::vector<std::int16_t> pcm;
    double ptsSeconds = 0;
};
struct DecodedMovieEvent {
    MovieEventKind kind = MovieEventKind::Video;
    DecodedMovieVideo video;
    DecodedMovieAudio audio;
};

// EA packets stay in their original container and are decoded in process.
// EndOfStream means both codecs have drained, not merely encoded file EOF.
class NativeMovieDecoder final {
public:
    NativeMovieDecoder();
    ~NativeMovieDecoder();
    NativeMovieDecoder(const NativeMovieDecoder&) = delete;
    NativeMovieDecoder& operator=(const NativeMovieDecoder&) = delete;
    bool Open(const std::filesystem::path&, std::string& error);
    MovieDecodeResult Next(DecodedMovieEvent&, std::string& error);
    void Close();
private:
    friend class NativeEaAudioDecoder;
    struct State;
    std::unique_ptr<State> state_;
};

// The identical EA ADPCM R3 packet path (including authored quad ambience)
// is also used by .mus
// segments. Inputs exclude the eight-byte SCHl/SCDl container headers.
class NativeEaAudioDecoder final {
public:
    NativeEaAudioDecoder();
    ~NativeEaAudioDecoder();
    NativeEaAudioDecoder(const NativeEaAudioDecoder&) = delete;
    NativeEaAudioDecoder& operator=(const NativeEaAudioDecoder&) = delete;
    bool Open(std::span<const std::uint8_t> header, std::string& error);
    bool Decode(std::span<const std::uint8_t> packet, DecodedMovieAudio& output,
                std::string& error);
    MovieDecodeResult Drain(DecodedMovieAudio& output, std::string& error);
    void Close();
private:
    std::unique_ptr<NativeMovieDecoder::State> state_;
};
} // namespace nfs::video
