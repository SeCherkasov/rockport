#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::audio {
struct NativeNisStreamSelection {
    std::filesystem::path file;
    unsigned descriptor=0,variantMask=0,mode=0,bankKey=0,row=0;
    std::uint64_t offset=0,end=0;
};
// NIS_Select_Start's installed CSI/EVT/IDX records own the selection. The
// caller supplies the scene selected by the activity, never a guessed sample.
bool ReadNativeNisStartSelection(const std::filesystem::path& root,
    std::string_view scene,unsigned variant,unsigned mode,
    NativeNisStreamSelection&,std::string& error);

// SoundFX_Select consumes the two words in aud_moment_strm's authored base.
bool ReadNativeSoundEffectSelection(const std::filesystem::path&,unsigned,unsigned,
    NativeNisStreamSelection&,std::string& error);
bool ReadNativeCellCallSelection(const std::filesystem::path&,unsigned call,
    NativeNisStreamSelection&,std::string& error);

struct NativeNisPcm {
    unsigned rate=0,channels=0;
    // EA's channel order is retained here, before the playback device mapping.
    std::vector<std::int16_t> samples;
};
bool DecodeNativeNisStream(const NativeNisStreamSelection&,NativeNisPcm&,
                          std::string& error);

// The countdown releases the exclusive mode4 stream exactly once at 3.
// GO only drops channel flag8 in i686; it does not cut this stream short.
class NativeNisCountdownAudio final {
public:
    NativeNisCountdownAudio();
    ~NativeNisCountdownAudio();
    bool Load(const std::filesystem::path& root,std::string_view scene,
              unsigned variant,std::string& error);
    bool Load(const std::filesystem::path& root,std::string_view scene,
              unsigned variant,std::string& error,unsigned mode);
    bool LoadSelection(const NativeNisStreamSelection&,std::string& error);
    bool LoadPlaylist(std::span<const NativeNisStreamSelection>,std::string& error);
    void Stop();
    bool Finished() const;
    bool IsPlaying() const;
    bool Start(std::string& error);
    bool Pump(bool paused,std::string& error);
    void SetVolume(float);
    void SetStereoLevels(float left,float right);
    const NativeNisStreamSelection& Selection() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace nfs::audio
