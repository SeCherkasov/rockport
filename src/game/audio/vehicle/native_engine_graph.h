#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// Typed C++ owner of the CAR AEMS signal graph. The serialized template,
// curves and sample choices are data; module instructions are not interpreted
// or executed on the host.
class NativeEngineGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,std::string& error);
    std::span<const Player> Update(std::span<const int,26>,float milliseconds,const NativeSirenGraph::Random&);
    std::span<const unsigned> Samples()const{return samples_;}
    void PlayerFinished(unsigned index);
private:
    NativeSirenGraph core_;
    std::vector<unsigned> nodes_,samples_;
    std::array<Player,8> players_{};
    std::array<unsigned,8> playerNodes_{};
    unsigned p(unsigned index)const{return nodes_.at(index);}
    unsigned Mux(unsigned);
    unsigned Divide(unsigned);
    unsigned Oscillator(unsigned);
    unsigned PlayerStep(unsigned,unsigned);
    void SetPlayerParameter(unsigned,unsigned,int);
    void Step();
};
}
