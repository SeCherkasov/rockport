#pragma once

#include "game/audio/music/native_pursuit_music_graph.h"

#include <filesystem>
#include <memory>
#include <span>
#include <cstdint>
#include <string>
#include <vector>

namespace nfs::audio {

struct MenuMusicTrack {
    std::string artist, title, album;
    unsigned event = 0;
    unsigned defaultContexts = 0;
    std::vector<unsigned> segments;
};
struct NativeMusicPlaybackSnapshot {
    bool playing=false,title=false,pursuit=false,ambience=false,preview=false;
    bool decoderOpen=false,trackEnded=false,deviceStarted=false;
    unsigned sampleRate=0,queuedFrames=0,arrangement=0,segment=0,decodedChannels=0;
    int node=-1;
    float gain=0;
    std::uint64_t submittedFrames=0,unequalFrames=0,nonzeroFrames=0;
};

bool ReadNativeMusicRoster(const std::filesystem::path&,std::vector<MenuMusicTrack>&,std::string&);

// The installed attributes and PFData map own
// the catalogue, segment order and compressed audio; no song data lives here.
class NativeMenuMusic final {
public:
    NativeMenuMusic();
    ~NativeMenuMusic();
    NativeMenuMusic(const NativeMenuMusic&) = delete;
    NativeMenuMusic& operator=(const NativeMenuMusic&) = delete;
    bool Load(const std::filesystem::path& dataRoot, std::string& error);
    // StartFrontEnd/StartNewGamePlay install a new PFData service owner.
    // Song changes, previews and RestartRace retain that owner's timer.
    void InstallOwner();
    bool PumpTitle(float gain, std::string& error);
    bool Pump(bool active, std::string& error);
    bool PumpAmbience(unsigned bank,float gain,std::string& error);
    bool PumpLicensed(bool driving,std::span<const std::uint8_t> profile,float gain,std::string& error);
    // arrangement is SFXObj_PFEATrax+144, control is ReceiveControl4DFB80's
    // signed byte from SpeechFlowController71F4A0. Events are PFData keys.
    bool PumpPursuit(std::int8_t control,float gain,std::string& error);
    bool PumpPursuit(unsigned arrangement,std::int8_t control,float gain,std::string& error);
    bool PursuitEvent(unsigned event,std::string& error);
    bool PursuitStarted() const;
    bool PursuitFinished() const;
    std::vector<NativePursuitMusicGraph::Signal> TakePursuitSignals();
    bool Preview(unsigned track,std::string& error);
    void CancelPreview();
    // Consumed after the requested PFData part marker becomes active.
    const MenuMusicTrack* TakeStartedTrack();
    const std::vector<MenuMusicTrack>& Tracks() const;
    // Read-only diagnostic witness; no queue collection, decoding or playback.
    NativeMusicPlaybackSnapshot PlaybackSnapshot() const;
    void Stop();
private:
    bool PumpSegments(std::span<const unsigned> segments, std::string& error);
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace nfs::audio
