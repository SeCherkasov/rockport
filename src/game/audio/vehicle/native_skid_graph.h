#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
namespace nfs::audio {
// FX_SKID's actual AEMS module. Only the external initial context, curves and
// selectors are loaded; the resource's IA-32 instructions are never executed.
class NativeSkidGraph final {
public:
    using Player=NativeSirenGraph::Player;
    bool Load(const std::filesystem::path&,std::string&);
    void Restart();
    std::span<const Player> Update(std::span<const int,22>,float milliseconds,
                                   const NativeSirenGraph::Random&);
    void PlayerFinished(unsigned);
    std::span<const unsigned> Samples() const{return samples_;}
private:
    NativeSirenGraph core_;
    std::vector<std::uint8_t> initial_;
    std::vector<unsigned> samples_;
    std::array<Player,7> players_{};
    std::array<unsigned,7> playerNodes_{};
    bool finished_=false;
    unsigned PlayerStep(unsigned,unsigned);
    unsigned Maximum(unsigned);
    unsigned AddCounted(unsigned);
    unsigned Divide(unsigned);
    unsigned Shuffle(unsigned);
    unsigned Delay(unsigned);
    unsigned Oscillator(unsigned);
    unsigned Mux(unsigned);
    unsigned Destroy(unsigned);
    void Step();
};
}
