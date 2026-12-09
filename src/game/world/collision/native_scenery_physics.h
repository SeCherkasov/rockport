#pragma once
#include <cstdint>
#include "game/world/scenery/native_scenery_sequences.h"
#include <array>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace nfs::car { class NativeDrivingVehicle; }
namespace nfs::render { class NativeTrackArchive; struct NativeTrackInstance; }
namespace nfs::world {
class NativeTrackCollision;
struct NativeSceneryBodyCounts {
    unsigned total=0,active=0,enabledActive=0;
};
struct NativeSceneryContact {
    std::uintptr_t identity=0;
    unsigned collectionKey=0;
    int costToState=0;
    // Smackable.source.slot54 (6725E0): false for an attached model part.
    bool sourceOwnerMissing=true;
    bool directPlayerContact=false;
};
struct NativeSceneryMomentStream {
    std::uintptr_t sourceOwner=0;
    unsigned sceneryRecord=~0u;
    std::array<float,3> position{};
    std::string name;
};
struct NativeSceneryRaceNis {
    std::uintptr_t sourceOwner=0;
    unsigned sceneryRecord=~0u,marker=0,player=0,track=0;
    std::string scene,type,preMovie,postMovie;
};
struct NativeSceneryBreakerZone {
    unsigned sceneryRecord=~0u;
    std::uintptr_t sourceOwner=0;
    std::array<float,3> centre{};
    float radius=0,duration=0;
};
struct NativeSceneryVisualEffect {
    std::uintptr_t owner=0;
    unsigned sceneryRecord=~0u;
    float time=0,strength=0;
    std::string name;
    std::array<float,3> position{},heading{};
    unsigned target=0;
    bool local=false,stop=false;
};
class NativeSceneryPhysics final {

public:
    NativeSceneryPhysics();
    ~NativeSceneryPhysics();
    bool Load(const std::filesystem::path&,std::string&);
    bool Sync(const render::NativeTrackArchive&,std::string&,unsigned placementMask=0);
    bool Restore(const render::NativeTrackArchive&,std::string&,unsigned placementMask=0);
    bool SpawnRoadblockProp(const render::NativeTrackArchive&,unsigned identity,
        const std::string& resource,unsigned collectionKey,const std::array<float,16>& pose,
        bool spikes,std::string&);
    void RemoveRoadblockProps(std::span<const unsigned> identities);
    std::vector<render::NativeTrackInstance> RoadblockProps() const;
    std::span<const unsigned> SpikeHits() const;
    bool Step(float,std::span<car::NativeDrivingVehicle* const>,NativeTrackCollision&,std::string&);
    //631A50/63B320: one authored ESpawnFragment payload, including its event word.
    // The sequencer producer supplies the parent scenery record; no resource keys
    // or activation times are inferred from a whole-model collision.
    bool SpawnFragment(const render::NativeTrackArchive&,unsigned sceneryRecord,
                       std::span<const unsigned,12> payload,std::string&);
    // Render copies borrow the owner's current transform; archive records stay authored.
    void Apply(render::NativeTrackInstance&) const;
    std::span<const NativeSceneryContact> Contacts() const;
    std::span<const NativeSceneryVisualEffect> VisualEffects() const;
    bool EffectOwnerTransform(std::uintptr_t owner,std::array<float,16>& transform,
                              std::array<float,3>& velocity) const;
    unsigned BodyCount() const;
    // Diagnostic snapshot; active includes disabled bodies retaining that flag.
    NativeSceneryBodyCounts BodyCounts() const;
    float LastGameplayMoment() const;
    std::span<const NativeSceneryMomentStream> MomentStreams() const;
    std::span<const NativeSceneryRaceNis> RaceNisEvents() const;
    std::span<const NativeSceneryBreakerZone> BreakerZones() const;
private:
    bool StepExplosions(float,std::span<car::NativeDrivingVehicle* const>,std::string&);
    bool DispatchImpacts(std::span<car::NativeDrivingVehicle* const>,std::string&);
    bool DispatchSequenceEvents(std::vector<NativeScenerySequences::Event>&,std::string&);
    bool SpawnSequenceFragment(const render::NativeTrackArchive&,unsigned,std::uintptr_t,
        std::span<const unsigned,12>,std::string&);
    struct State;
    std::unique_ptr<State> state_;
};
}
