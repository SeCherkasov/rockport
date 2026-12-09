#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace nfs::world {
// Direct authored state transitions, preserving descriptor order and the real
// source owner. Rendering/NIS callbacks remain with their respective services.
class NativeScenerySequences {
public:
    using Fragment = std::array<unsigned,12>;
    struct Event {
        std::uintptr_t owner=0;
        float time=0;
        unsigned bytes=0;
        Fragment words{};
        // EPlayRaceNIS owns the strings resolved from this resource group.
        std::array<std::string,4> text;
    };
    NativeScenerySequences();
    ~NativeScenerySequences();
    void Forget(std::uintptr_t owner);
    bool Init(const std::filesystem::path& root,std::string& error);
    bool HasSystem(unsigned collectionKey,unsigned systemKey) const;
    bool OnImpact(std::uintptr_t owner,unsigned collectionKey,unsigned systemKey,
                  float normalizedStrength,float time,std::vector<Event>& out,
                  std::string& error);
    // RigidBody697050 broadcasts the direct Detach stimulus to every system.
    bool OnStimulus(std::uintptr_t owner,unsigned collectionKey,unsigned stimulus,float time,
                    std::vector<Event>& out,std::string& error);
    bool OnDetach(std::uintptr_t owner,unsigned collectionKey,float time,
                  std::vector<Event>& out,std::string& error);
    bool Offer(std::uintptr_t owner,unsigned collectionKey,unsigned systemKey,
               unsigned stimulus,float time,std::vector<Event>& out,std::string& error);
    bool Advance(float simulationTime,std::vector<Event>& out,std::string& error);
private:
    bool ProcessStimuli(std::uintptr_t owner,unsigned collectionKey,unsigned systemKey,
                        std::span<const unsigned> stimuli,float time,
                        std::vector<Event>& out,std::string& error);
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace nfs::world
