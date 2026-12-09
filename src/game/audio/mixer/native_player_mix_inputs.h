#pragma once
#include "game/audio/mixer/native_mix_envelope.h"
#include "game/audio/mixer/native_player_mix_output.h"
#include "game/audio/vehicle/native_siren_mix.h"
#include <map>
namespace nfs::audio {
// Reachable MAPOUTPUT inputs for one live player sound object. Publications
// retain the original pass order; recursive dependencies are never evaluated
// recursively during a frame, so parent channels see prior child values.
class NativePlayerMixInputs final {
public:
    using Query=NativePlayerMixOutput::NumericQuery;
    bool Load(const std::filesystem::path&,std::span<const unsigned> roots,
              std::span<const unsigned> spatialRoots,std::string&);
    bool Advance(float seconds,const Query&,std::optional<std::array<unsigned,16>> position,
                 unsigned listenerMode,std::string&,std::optional<std::array<unsigned,16>> rearPosition=std::nullopt);
    std::optional<int> Read(unsigned) const;
    std::optional<NativePlayerMixOutput::Spatial> Position(unsigned) const;
private:
    struct Note {unsigned header=0,parameters=0;std::vector<unsigned> modifiers;int sample=0,level=0;};
    struct Envelope {NativeMixEnvelope state;std::vector<unsigned> modifiers;};
    struct Bounded {unsigned bounds=0;std::vector<unsigned> inputs;int total=0;};
    struct Spatial {std::vector<std::array<unsigned,6>> curves;NativeSirenMix::Spatial state;};
    std::map<unsigned,Note> notes_;
    std::map<unsigned,Envelope> envelopes_;
    std::map<unsigned,Bounded> bounded_;
    std::map<unsigned,Spatial> spatial_;
    std::vector<unsigned> publishers_;
    std::optional<int> Value(unsigned,bool numeric,const Query&) const;
    void Step(float milliseconds,const Query&,std::optional<std::array<unsigned,16>>&,unsigned,
              std::optional<std::array<unsigned,16>>&);
};
}
