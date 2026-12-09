#include "game/race/session/native_safehouse_zones.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/math/precision_arithmetic.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/physics/native_collision_body.h"
#include <bit>
#include <cmath>

namespace nfs::race::native {
bool NativeSafehouseZones::Load(const std::filesystem::path& root,std::string& error) {
    attrib::NativeAttributeAccess attributes;
    if(!attributes.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    std::vector<NativeSafehouseZone> zones;
    // ConstructRotatedPlacement601790 / GameplayTrigger::InitializePlacement:
    // enumerate instances of the authored safehouse trigger template. The
    // referenced respawn collection is a placement, never another menu gate.
    for(const auto& collection:attributes.image.collections) {
        if(collection.owner!=0x5cea9d46u)continue;
        auto* current=&collection;
        bool safehouse=false;
        for(unsigned depth=0;current&&depth<1024;++depth) {
            if(current->parent==0x326427bbu){safehouse=true;break;}
            current=attributes.image.Find(collection.owner,current->parent);
        }
        if(!safehouse)continue;
        NativeSafehouseZone zone;
        zone.collectionKey=collection.key;
        zone.respawnKey=attributes.Number(collection,0x2241f4cdu);
        zone.radius=std::bit_cast<float>(attributes.Number(collection,0x39bf8002u));
        zone.maximumCareerBin=std::bit_cast<int>(attributes.Number(collection,0x6ce23062u));
        if(!zone.respawnKey||!attributes.image.Find(collection.owner,zone.respawnKey)||
           !std::isfinite(zone.radius)||zone.radius<=0) {
            error="invalid authored safehouse menu-gate placement";return false;
        }
        if(!ReadNativeRacePlacement(attributes,collection.key,zone.placement,error))return false;
        zones.push_back(zone);
    }
    if(zones.empty()){error="no authored safehouse menu gates";return false;}
    zones_=std::move(zones);contact_=~0u;error.clear();return true;
}
NativeTriggerSweep::NativeTriggerSweep(car::NativeDrivingVehicle& vehicle,float elapsed)
    :speed(vehicle.State().speed),bodyRadius(vehicle.ContactBody().body.broadphaseRadius),seconds(elapsed) {
    const auto& body=vehicle.State();
    math::WithPrecision([&]<class Real>() {
        for(unsigned axis=0;axis<3;++axis) {
            const float motion=math::StoreCalculation32(Real(seconds)*Real(body.velocity[axis]));
            centre[axis]=math::StoreCalculation32(Real(motion)+Real(body.body[12+axis]));
        }
    });
}
bool NativeTriggerSweep::TouchesCylinder(const NativeRacePose& placement,float radius)const {
    return math::WithPrecision([&]<class Real>() {
        const Real reach=Real(speed)*Real(seconds)+Real(bodyRadius)+Real(radius);
        const float squared=math::StoreCalculation32(reach*reach);
        const Real dx=Real(placement.position[0])-Real(centre[0]);
        const Real dz=Real(placement.position[2])-Real(centre[2]);
        if(dx*dx+dz*dz>Real(squared))return false;
        const Real half=Real(radius)*Real(2);
        return Real(placement.position[1])-half<=Real(centre[1])+Real(bodyRadius)&&
            half+Real(placement.position[1])>Real(centre[1])-Real(bodyRadius);
    });
}
void NativeSafehouseZones::Update(car::NativeDrivingVehicle& vehicle,float seconds,bool eligible,unsigned careerBin) {
    contact_=~0u;
    if(!eligible)return;
    const NativeTriggerSweep sweep(vehicle,seconds);
    for(unsigned i=0;i<zones_.size();++i) {
        const auto& zone=zones_[i];
        if(zone.EnabledAtBin(careerBin)&&sweep.TouchesCylinder(zone.placement,zone.radius)) {contact_=i;break;}
    }
}
const NativeSafehouseZone* NativeSafehouseZones::Contact() const {
    return contact_<zones_.size()?&zones_[contact_]:nullptr;
}
}
