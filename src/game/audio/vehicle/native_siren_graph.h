#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// Native C++ owner of SIREN's fixed AEMS graph. Module instructions are never
// executed; its external template and keyed curves retain their authored data.
class NativeSirenGraph {
public:
    struct Player { unsigned selector;bool active,restart;std::array<int,9> parameters; };
    using Random=std::function<unsigned()>;
    bool Load(const std::filesystem::path&,std::string&);
    // milliseconds is the original AudioUpdateRate, not the simulation dt.
    std::span<const Player> Update(std::span<const int,9>,float milliseconds,const Random&);
    std::span<const std::uint8_t> Context()const{return data_;}
    void Restore(std::span<const std::uint8_t>);
private:
    friend class NativeEngineGraph;
    friend class NativeHelicopterGraph;
    friend class NativeNitrousGraph;
    friend class NativeSkidGraph;
    friend class NativeCameraSoundGraph;
    friend struct NativeAemsGraphPlayer;
    friend class NativeCollisionStitchGraph;
    std::vector<std::uint8_t> image_,data_;
    std::array<Player,5> players_{};
    float elapsed_=0;
    const Random* random_=nullptr;
    unsigned U(unsigned) const;
    int I(unsigned) const;
    float F(unsigned) const;
    unsigned B(unsigned)const;
    unsigned H(unsigned)const;
    void W(unsigned,unsigned);
    void V(unsigned,float);
    void Byte(unsigned,unsigned);
    unsigned Take(unsigned);
    unsigned Pick(unsigned);
    unsigned Latch(unsigned);
    unsigned Tick(unsigned);
    unsigned First(unsigned);
    unsigned Any(unsigned);
    unsigned Envelope(unsigned);
    void Arm(unsigned);
    unsigned Curve(unsigned);
    unsigned Room(unsigned);
    unsigned Product(unsigned);
    unsigned Ramp(unsigned);
    unsigned Sum(unsigned);
    unsigned Triple(unsigned);
    unsigned PlayerStep(unsigned,unsigned);
    void Step();
};
}
