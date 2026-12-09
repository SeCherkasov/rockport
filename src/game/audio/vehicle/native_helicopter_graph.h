#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// Fixed FX_Helicopter AEMS owner. Only its template/curves/sample tables are
// read from ABKC; resource module instructions are never interpreted.
class NativeHelicopterGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,std::string&);
    std::span<const Player> Update(std::span<const int,12>,float milliseconds,const NativeSirenGraph::Random&);
    void PlayerFinished(unsigned);
    std::span<const unsigned> Samples()const{return samples_;}
private:
    NativeSirenGraph core_;
    std::vector<unsigned> samples_;
    std::array<Player,13> players_{};
    std::array<unsigned,13> playerNodes_{};
    unsigned StepRange(unsigned);
    unsigned Shuffle(unsigned);
    unsigned Oscillator(unsigned);
    unsigned PlayerStep(unsigned,unsigned);
    unsigned Mux(unsigned);
    void Step();
};
}
