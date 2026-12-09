#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// The installed AEMS_StichCollision module reached by SampleWrapper4C7A00.
// This executes its C++ graph; the IA-32 function bytes remain resource data.
class NativeCollisionStitchGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,std::string& error);
    void Restart();
    // ReleaseChain831182 visits the +0C watcher -> RaiseWordAt10_81A80F.
    void RequestRelease();
    using Playback=std::function<std::array<int,2>(const Player&)>;
    const Player& Update(std::span<const int,10>,float milliseconds,const Playback&);
    void PlayerFinished();
    bool Finished() const{return finished_;}
    std::span<const unsigned> Samples() const{return samples_;}
private:
    NativeSirenGraph core_;
    std::vector<std::uint8_t> initial_;
    std::vector<unsigned> samples_,selectors_;
    const Playback* playback_=nullptr;
    Player player_{};
    bool finished_=false;
    unsigned Mux(unsigned);
    unsigned PlayerStep(unsigned);
    void Step();
};
}
