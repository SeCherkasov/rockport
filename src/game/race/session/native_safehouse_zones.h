#pragma once

#include "game/race/routes/native_race_route.h"
#include <span>

namespace nfs::race::native {
// CheckRigidBody7669F0 against radius-authored gameplay placements.
struct NativeTriggerSweep {
    std::array<float,3> centre;
    float speed,bodyRadius,seconds;
    explicit NativeTriggerSweep(car::NativeDrivingVehicle& vehicle,float seconds);
    bool TouchesCylinder(const NativeRacePose& placement,float radius) const;
};
struct NativeSafehouseZone {
    unsigned collectionKey=0,respawnKey=0;
    NativeRacePose placement;
    float radius=0;
    int maximumCareerBin=0;
    bool EnabledAtBin(unsigned bin) const {return maximumCareerBin<=0||bin<=unsigned(maximumCareerBin);}
};

// The ordinary gpcore menu-gate placements, independent of the first
// safehouse's career-intro activity and of minimap category preferences.
class NativeSafehouseZones {
public:
    bool Load(const std::filesystem::path&,std::string& error);
    void Update(car::NativeDrivingVehicle&,float seconds,bool eligible,unsigned careerBin);
    const NativeSafehouseZone* Contact() const;
    std::span<const NativeSafehouseZone> Zones() const {return zones_;}
private:
    std::vector<NativeSafehouseZone> zones_;
    unsigned contact_=~0u;
};
}
