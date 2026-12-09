#pragma once
#include "game/audio/banks/native_abk_bank.h"
#include <filesystem>
#include <array>
#include <span>
#include <string>
#include <vector>
namespace nfs::audio {
// PCM sink for the resolved AemsBankPlayer outputs. A CARSFX siren state
// is a graph input; it must not be used as a sample selector directly.
class NativeSirenPlayback {
public:
    bool Load(const std::filesystem::path& bank, std::string& error);
    bool LoadSamples(const std::filesystem::path&,std::span<const unsigned>,std::string& error);
    // Each graph player retains its own cursor, including silent intervals.
    // selector is the authored selector row, not the BNKl sample ordinal.
    // Rate0 keeps the live voice/cursor for a later ordinary pitch update.
    bool SetPlayer(unsigned player, unsigned selector, float rate, float left,
                   float right, bool looping, bool restart, std::string& error);
    void StopPlayer(unsigned player);
    bool PlayerFinished(unsigned player) const;
    // AemsBankPlayer81A451 reports remaining and elapsed source milliseconds.
    std::array<int,2> PlayerPosition(unsigned player) const;
    bool SampleLoops(unsigned selector) const;
    void Stop();
    void Render(std::span<std::int16_t> stereo, unsigned sampleRate);
    std::span<const unsigned> Selector() const { return selector_; }
private:
    struct Player {
        unsigned sample=0;
        double cursor=0;
        float rate=1,left=0,right=0;
        bool active=false,looping=false;
    };
    NativeAbkBank bank_;
    std::vector<unsigned> selector_;
    std::vector<Player> players_;
};
}
