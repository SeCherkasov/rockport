#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// Fixed FX_NITROUS / FX_PURGE graphs. Only authored templates, curves and
// selector tables are loaded; the resource's IA-32 code is never executed.
class NativeNitrousGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,bool purge,std::string&);
    void Restart();
    std::span<const Player> Update(std::span<const int>,float,const NativeSirenGraph::Random&);
    void PlayerFinished(unsigned);
    bool Finished()const{return finished_;}
    std::span<const unsigned> Samples()const{return samples_;}
private:
    NativeSirenGraph core_;
    std::vector<std::uint8_t> initial_;
    std::vector<unsigned> samples_,playerNodes_;
    std::vector<Player> players_;
    bool purge_=false,variant_=false,finished_=false;
    unsigned PlayerStep(unsigned,unsigned);
    unsigned Mux(unsigned);
    unsigned Delay(unsigned);
    void EffectStep();
    void PurgeStep();
};
}
