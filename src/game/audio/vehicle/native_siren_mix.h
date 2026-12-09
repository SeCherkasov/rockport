#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// The active CopCar branch of MAPOUTPUT: spatial controls 0..2, notes 0/1,
// SFX subchannels and packed records 8/9. Runtime state contains no addresses.
class NativeSirenMix final {
public:
    struct Spatial {
        unsigned angle=0;
        int attenuationDb=-10000,attenuation=0,pitch=0;
        float previousDistance=0,swing=0;
    };
    struct Voice {
        std::array<unsigned,16> position{};
        std::array<unsigned,16> packed{};
        std::array<Spatial,3> spatial{};
        int proximityDb=0,expansionDb=0;
    };
    struct Shared {
        // Signed hundredths of dB published by the existing mixer owners.
        // Newly created, untriggered envelopes publish zero (4F17F0).
        int uvEsBoost=0,igCompression=0,pursuitBreakPitch=0;
        float master=1,sfx=1;
        int skidsSideMagnitude=0;
    };
    static void EvaluateSpatial(Spatial&,std::span<const std::array<unsigned,6>>,
                                std::array<unsigned,16>& position,unsigned listenerMode);
    bool Load(const std::filesystem::path& path,std::string& error);
    void Update(std::span<Voice* const> voices,unsigned listenerMode,const Shared&);
    const std::vector<unsigned>& ResourceWords()const{return words_;}
private:
    std::vector<unsigned> words_;
    std::array<std::vector<std::array<unsigned,6>>,3> curves_;
    std::array<std::vector<unsigned>,2> descriptors_;
    int seed_=0,groupLow_=0,groupHigh_=0;
    unsigned noteExpansion_=0,noteProximity_=0,sfxHeader_=0,sfxParameters_=0;
    void StepSpatial(Voice&,unsigned,unsigned);
    int Note(unsigned header,int attenuation,unsigned parameters)const;
};
}
