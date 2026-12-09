#include "game/video/playback/native_movie_player.h"

#include "game/video/streams/native_movie_decoder.h"
#include "platform/native_frontend_window.h"
#include "platform/render/native.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <limits>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::video {
namespace {
using Clock = std::chrono::steady_clock;

class MovieAudioOutput {
public:
    ~MovieAudioOutput() { Close(); }
    bool Submit(DecodedMovieAudio&& audio, std::string& error) {
        if (!audio.sampleRate || audio.sampleRate > 384000 || !audio.channels || audio.channels > 8 ||
            !std::isfinite(audio.ptsSeconds) || audio.ptsSeconds < 0 ||
            audio.pcm.size() % audio.channels) {
            error = "invalid decoded movie audio format";
            return false;
        }
        if (audio.pcm.empty()) return true;
        if (!rate_ && !Open(audio.sampleRate, audio.channels, error)) return false;
        if (audio.sampleRate != rate_ || audio.channels != channels_) {
            error = "movie audio format changed during playback";
            return false;
        }
        if (audio.pcm.size() > std::numeric_limits<unsigned>::max() / sizeof(std::int16_t)) {
            error = "movie audio packet is too large";
            return false;
        }
        const auto bytes = static_cast<unsigned>(audio.pcm.size() * sizeof(std::int16_t));
#ifdef _WIN32
        Collect();
        auto block = std::make_unique<Block>();
        block->pcm = std::move(audio.pcm);
        block->header.lpData = reinterpret_cast<char*>(block->pcm.data());
        block->header.dwBufferLength = bytes;
        if (waveOutPrepareHeader(device_, &block->header, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
            error = "cannot prepare movie wave output";
            return false;
        }
        if (waveOutWrite(device_, &block->header, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
            waveOutUnprepareHeader(device_, &block->header, sizeof(WAVEHDR));
            error = "cannot queue movie wave output";
            return false;
        }
        blocks_.push_back(std::move(block));
#else
        if (SDL_QueueAudio(device_, audio.pcm.data(), bytes) != 0) {
            error = std::string("cannot queue movie audio: ") + SDL_GetError();
            return false;
        }
        emptySince_ = {};
#endif
        submittedFrames_ += bytes / (channels_ * sizeof(std::int16_t));
        return true;
    }
    bool Start(std::string& error) {
        if (!rate_ || started_) return true;
#ifdef _WIN32
        if (waveOutRestart(device_) != MMSYSERR_NOERROR) {
            error = "cannot start movie wave output";
            return false;
        }
#else
        (void)error;
        SDL_PauseAudioDevice(device_, 0);
#endif
        started_ = true;
        return true;
    }
    double QueuedSeconds() {
        if (!rate_) return 0;
#ifdef _WIN32
        Collect();
        std::uint64_t bytes = 0;
        for (const auto& block : blocks_) bytes += block->header.dwBufferLength;
#else
        const std::uint64_t bytes = SDL_GetQueuedAudioSize(device_);
#endif
        return double(bytes) / (rate_ * channels_ * sizeof(std::int16_t));
    }
    bool Drained() {
        if (!rate_) return true;
#ifdef _WIN32
        Collect();
        return blocks_.empty();
#else
        if (SDL_GetQueuedAudioSize(device_) != 0) {
            emptySince_ = {};
            return false;
        }
        // SDL's queue ends when its callback hands the final samples to the
        // device. Retain one obtained device period before retiring playback.
        const auto now = Clock::now();
        if (emptySince_ == Clock::time_point{}) emptySince_ = now;
        return std::chrono::duration<double>(now - emptySince_).count() >= period_;
#endif
    }
    std::uint64_t SubmittedFrames() const { return submittedFrames_; }
    void Close() {
#ifdef _WIN32
        if (device_) {
            waveOutReset(device_);
            for (auto& block : blocks_)
                waveOutUnprepareHeader(device_, &block->header, sizeof(WAVEHDR));
            blocks_.clear();
            waveOutClose(device_);
            device_ = nullptr;
        }
#else
        if (device_) {
            SDL_PauseAudioDevice(device_, 1);
            SDL_ClearQueuedAudio(device_);
            SDL_CloseAudioDevice(device_);
            device_ = 0;
        }
        emptySince_ = {};
#endif
        rate_ = channels_ = 0;
        started_ = false;
    }
private:
    bool Open(unsigned rate, unsigned channels, std::string& error) {
#ifdef _WIN32
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = static_cast<WORD>(channels);
        format.nSamplesPerSec = rate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = static_cast<WORD>(channels * 2);
        format.nAvgBytesPerSec = rate * format.nBlockAlign;
        if (waveOutOpen(&device_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            error = "cannot open movie wave output";
            return false;
        }
        if (waveOutPause(device_) != MMSYSERR_NOERROR) {
            waveOutClose(device_); device_ = nullptr;
            error = "cannot pause movie wave output for prebuffering";
            return false;
        }
#else
        SDL_AudioSpec desired{}, obtained{};
        desired.freq = static_cast<int>(rate);
        desired.channels = static_cast<Uint8>(channels);
        desired.format = AUDIO_S16SYS;
        desired.samples = 1024;
        device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
        if (!device_) {
            error = std::string("cannot open movie audio: ") + SDL_GetError();
            return false;
        }
        period_ = double(obtained.samples) / obtained.freq;
#endif
        rate_ = rate; channels_ = channels;
        return true;
    }
#ifdef _WIN32
    struct Block { WAVEHDR header{}; std::vector<std::int16_t> pcm; };
    void Collect() {
        while (!blocks_.empty() && (blocks_.front()->header.dwFlags & WHDR_DONE)) {
            auto& header = blocks_.front()->header;
            if (waveOutUnprepareHeader(device_, &header, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) break;
            blocks_.pop_front();
        }
    }
    HWAVEOUT device_ = nullptr;
    std::deque<std::unique_ptr<Block>> blocks_;
#else
    SDL_AudioDeviceID device_ = 0;
    double period_ = 0;
    Clock::time_point emptySince_{};
#endif
    unsigned rate_ = 0, channels_ = 0;
    std::uint64_t submittedFrames_ = 0;
    bool started_ = false;
};
} // namespace

struct NativeMoviePlayer::State {
    NativeMovieDecoder decoder;
    MovieAudioOutput audio;
    std::deque<DecodedMovieVideo> frames;
    Clock::time_point started{};
    void* image = nullptr;
    void* device = nullptr;
    unsigned width = 0, height = 0;
    double lastVideoEnd = 0;
    std::uint64_t presented = 0, uploaded = 0, lastPresented = 0;
    bool eof = false, finished = false;

    ~State() { if (image) platform::render::native::ReleaseObject(image); }
};

NativeMoviePlayer::NativeMoviePlayer() = default;
NativeMoviePlayer::~NativeMoviePlayer() = default;

bool NativeMoviePlayer::Open(const std::filesystem::path& path, std::string& error) {
    Close();
    auto state = std::make_unique<State>();
    if (!state->decoder.Open(path, error)) return false;
    state_ = std::move(state);
    return true;
}

bool NativeMoviePlayer::Pump(platform::frontend::Window& window,
                             unsigned elapsedMs, std::string& error) {
    (void)elapsedMs;
    if (!state_) { error = "movie playback is not open"; return false; }
    auto& state = *state_;
    if (state.finished) return true;
    if (!window.Device()) { error = "movie playback requires a graphics device"; return false; }
    if (state.device && state.device != window.Device()) {
        error = "movie graphics device changed during playback";
        return false;
    }
    state.device = window.Device();
    const bool firstPump = state.started == Clock::time_point{};
    double elapsed = firstPump ? 0 :
        std::chrono::duration<double>(Clock::now() - state.started).count();
    // Decode a small lookahead, retaining codec reference frames internally.
    // Neither decoded video nor queued PCM grows to the full movie's size.
    for (unsigned packets = 0; !state.eof && packets < 64; ++packets) {
        if ((!state.frames.empty() && state.frames.back().ptsSeconds > elapsed + 0.25) ||
            state.audio.QueuedSeconds() > 0.5) break;
        DecodedMovieEvent event;
        const auto result = state.decoder.Next(event, error);
        if (result == MovieDecodeResult::Error) return false;
        if (result == MovieDecodeResult::EndOfStream) { state.eof = true; break; }
        if (event.kind == MovieEventKind::Audio) {
            if (!state.audio.Submit(std::move(event.audio), error)) return false;
        } else {
            if (!std::isfinite(event.video.ptsSeconds) || event.video.ptsSeconds < 0 ||
                !std::isfinite(event.video.durationSeconds) || event.video.durationSeconds <= 0) {
                error = "invalid decoded movie frame time";
                return false;
            }
            state.lastVideoEnd = std::max(state.lastVideoEnd,
                event.video.ptsSeconds + event.video.durationSeconds);
            state.frames.push_back(std::move(event.video));
        }
    }
    DecodedMovieVideo frame;
    bool upload = false;
    if (!firstPump)
        elapsed = std::chrono::duration<double>(Clock::now() - state.started).count();
    while (!state.frames.empty() && state.frames.front().ptsSeconds <= elapsed) {
        frame = std::move(state.frames.front());
        state.frames.pop_front();
        upload = true;
    }
    if (upload) {
        if (!frame.width || !frame.height || frame.width > std::numeric_limits<unsigned>::max() / 4 ||
            frame.stride < frame.width * 4 ||
            std::uint64_t(frame.stride) * frame.height > frame.bgra.size() ||
            std::uint64_t(frame.stride) * frame.height > std::numeric_limits<unsigned>::max()) {
            error = "invalid decoded movie image dimensions";
            return false;
        }
        using namespace platform::render;
        if (!state.image || frame.width != state.width || frame.height != state.height) {
            if (state.image) native::ReleaseObject(state.image);
            state.image = nullptr;
            if (native::CreateImage(state.device, {{frame.width, frame.height}, gpu::Format::BGRA8},
                                    &state.image) != 0 || !state.image) {
                error = "cannot create movie video texture";
                return false;
            }
            state.width = frame.width; state.height = frame.height;
        }
        if (native::UploadImage(state.image, 0, frame.bgra.data(), frame.stride,
                                frame.stride * frame.height) != 0) {
            error = "cannot upload movie video texture";
            return false;
        }
        ++state.uploaded;
    }
    // Both sinks begin after the first bounded decode/upload, so decoder
    // startup cost cannot consume audio while the first image is still black.
    if (!state.audio.Start(error)) return false;
    if (firstPump) state.started = Clock::now();
    if (state.eof && state.frames.empty() && state.lastPresented == state.uploaded &&
        elapsed >= state.lastVideoEnd && state.audio.Drained()) {
        state.finished = true;
        state.decoder.Close();
    }
    return true;
}

void* NativeMoviePlayer::CurrentImage() const {
    return state_ ? state_->image : nullptr;
}

void NativeMoviePlayer::FrameDrawn() {
    if (state_ && state_->lastPresented != state_->uploaded) {
        ++state_->presented;
        state_->lastPresented = state_->uploaded;
    }
}

void NativeMoviePlayer::Skip() {
    if (!state_) return;
    state_->audio.Close();
    state_->decoder.Close();
    state_->frames.clear();
    state_->finished = true;
}
void NativeMoviePlayer::Close() { state_.reset(); }
bool NativeMoviePlayer::Finished() const { return state_ && state_->finished; }
double NativeMoviePlayer::PlaybackSeconds() const {
    if (!state_ || state_->started == Clock::time_point{}) return 0;
    return std::chrono::duration<double>(Clock::now() - state_->started).count();
}
std::uint64_t NativeMoviePlayer::PresentedFrames() const { return state_ ? state_->presented : 0; }
std::uint64_t NativeMoviePlayer::SubmittedAudioFrames() const {
    return state_ ? state_->audio.SubmittedFrames() : 0;
}

} // namespace nfs::video
