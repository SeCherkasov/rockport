#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// FX_Camera's installed AEMS graph. Its three player records and selectors
// remain authored bank data; only the node calls/connections are C++ code.
class NativeCameraSoundGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,std::string&);
    void Restart();
    void RequestRelease();
    std::span<const Player> Update(std::span<const int,8>,float milliseconds);
    void PlayerFinished(unsigned);
    bool Finished() const {return finished_;}
    std::span<const unsigned> Samples() const {return samples_;}
private:
    NativeSirenGraph core_;
    std::vector<std::uint8_t> initial_;
    std::array<Player,3> players_{};
    std::array<unsigned,3> playerNodes_{};
    std::vector<unsigned> samples_;
    bool finished_=false;
    unsigned PlayerStep(unsigned node,unsigned index);
    unsigned Destroy(unsigned node);
    void Step();
};
}
