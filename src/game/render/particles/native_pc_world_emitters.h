#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>
#include <utility>

namespace nfs::attrib { class NativeAttributeImage; }
namespace nfs::render {

struct NativeWorldEffectPlacement;

// Native ownership of the always-active PC world-effect records admitted by
// LoadWorldEffectsChunk (50CC60). Serialized link/cache words are never used
// as host pointers. Typed simulation and vertex expansion feed the renderer's
// separate graphics-resource owner.
class NativePcWorldEmitters {
public:
    struct Timer {
        int state=1;
        float remaining=0;
    };
    struct Particle {
        std::array<float,3> position{},velocity{},acceleration{};
        float size=0;
        std::uint32_t colour=0,uvFirst=0,uvLast=0xffffffffu;
        std::uint16_t life=0,spin=0,uvFrame=0;
        std::uint8_t initialSpin=0,spinJitter=0;
    };
    struct Vertex {
        float x,y,z;
        std::uint32_t colour;
        float u,v;
    };
    struct Emitter {
        std::uint32_t owner=0, key=0;
        float low=0, high=999999;
        // The fixed emitterdata layout consumed by 509B30 and 508C30.
        std::array<std::uint8_t,0x118> data{};
        std::array<float,16> colourCurve{},sizeCurve{};
        Timer timer;
        std::uint32_t seed=0;
        float fraction=0;
        bool forced=false;
        std::vector<Particle> particles;
    };
    struct Group {
        std::uint32_t key=0;
        // Argument passed to CreateGroupFromKey by 50CC60; this is not a
        // fabricated initialized EmitterGroup::field_18 value.
        std::uint32_t creationFlags=0x08020000u;
        float intensity=1;
        bool transient=false,enabled=true,visible=true,missingCollection=false;
        std::uintptr_t source=0;
        unsigned target=0;
        bool worldPlacement=false;
        unsigned section=0;
        std::size_t recordOffset=0;
        std::array<float,3> inheritedVelocity{};
        std::array<float,16> transform{};
        std::vector<Emitter> emitters;
    };
    bool Load(const std::filesystem::path&, const attrib::NativeAttributeImage&,
              std::string& error);
    // 786C40 -> 503B60: an authored group, armed once at the source marker.
    bool AddOneShot(const attrib::NativeAttributeImage&,unsigned groupKey,
                    const float transform[16],float intensity,std::string& error);
    bool SetNamed(const attrib::NativeAttributeImage&,std::uintptr_t source,unsigned target,
                  unsigned groupKey,const float transform[16],float intensity,
                  const std::array<float,3>& velocity,std::string&);
    bool SetWorldIcon(const attrib::NativeAttributeImage&,std::uintptr_t owner,unsigned collection,
                      unsigned groupKey,const float transform[16],bool resident,bool shown,std::string&);
    bool UpdateWorld(const attrib::NativeAttributeImage&,std::span<const NativeWorldEffectPlacement>,
                     const std::array<float,3>& eye,const std::array<float,3>& forward,
                     std::string& error);
    void StopNamed(std::uintptr_t source,unsigned target);
    // 744A50 owns attached groups separately from named scenery effects.
    bool SetVehicle(const attrib::NativeAttributeImage&,std::uintptr_t owner,unsigned anchor,
                    unsigned groupKey,const float transform[16],const std::array<float,3>& velocity,
                    bool enabled,const std::array<float,3>& eye,
                    const std::array<float,3>& forward,std::string&);
    void PruneVehicles(std::span<const std::pair<std::uintptr_t,unsigned>> anchors);
    void Advance(float seconds);
    void RemoveEffects(unsigned mask);
    static void BuildVertices(const Emitter&,const float* view,std::vector<Vertex>&);
    const std::vector<Group>& Groups() const { return groups_; }
private:
    bool BuildGroup(const attrib::NativeAttributeImage&,unsigned,Group&,std::string&);
    std::vector<Group> groups_;
    std::unordered_map<unsigned,float> worldRanges_;
    std::uint32_t timerSeed_=0xfeed0123u;
    // 50C160's dedicated seed at 8F29E8, independent of the gameplay RNG.
    std::uint32_t initializeSeed_=0x23985727u;
};

}
