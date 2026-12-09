#pragma once
#include "game/audio/vehicle/native_siren_mix.h"
#include "game/audio/mixer/native_mix_envelope.h"
#include <array>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// Semantic output blocks, addressed by the same packed key as GetPointer4B8ED0.
// Their lifetime belongs to the audio scene, independently of the current stream.
class NativeMomentMixParameters final {
public:
    void PublishTunnelOutputs(std::span<const int,7>);
    void PublishTunnel(bool inTunnel,int kind);
    // TrackPathManager727480 / Tunnel.FindTunnel: scenery XYZ, not camera eye.
    bool PublishTunnelZones(std::span<const unsigned char>,const float sceneryPosition[3],std::string&);
    // Construct4F5360 / SetOutCallback4B8EF0 initialize Common to zero.
    // MsgPlayMiscSound4EBDAD sets a pulse; RefreshLevels4EC0B0 consumes it.
    void MiscSound(unsigned kind);
    void EndCommonUpdate();
    bool Read(unsigned packedKey,int& value) const;
private:
    std::array<int,15> common_{};
    std::array<int,7> tunnel_{};
    bool tunnelPublished_=false;
};
// The main MAPOUTPUT output actually bound to aud_moment_strm.base8.
class NativeMomentMix final {
public:
    bool Initialize(const std::filesystem::path& path,std::string& error) {return Load(path,~0u,error);}
    bool Load(const std::filesystem::path&,unsigned volumeSlot,std::string& error);
    // 4F4270 samples progress BEFORE 4F17F0 advances envelope clocks.
    bool AdvanceExternal(float seconds,const NativeMomentMixParameters&,std::string& error);
    int Level(std::array<unsigned,16>& position,std::span<const float,7> gains,
              unsigned listenerMode,unsigned& azimuth);
private:
    using External=NativeMixEnvelope;
    std::vector<External> external_;
    struct Note {unsigned header=0,parameters=0;};
    std::vector<Note> notes_;
    std::vector<std::vector<std::array<unsigned,6>>> curves_;
    std::vector<NativeSirenMix::Spatial> spatial_;
    std::vector<unsigned> inputs_;
    int seed_=0,trim_=0;
    unsigned spatialIndex_=0;
    bool hasAzimuth_=false;
};
}
