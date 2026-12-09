#pragma once
#include "game/race/routes/native_race_route.h"
#include "game/ai/pursuit/native_police_population.h"
#include <algorithm>

namespace nfs::race::native {
inline bool ReadNativeRacePoliceSpawns(const attrib::NativeAttributeAccess& a,
        const attrib::NativeAttributeAccess::Collection& event,
        std::vector<ai::NativePoliceSpawn>& roster,std::string& error){
    const auto model=a.Text(event,0xd686d61eu);
    unsigned count=0;a.Value(event,0xf124b151u,0,&count);
    if(model.empty()||!count||count>8){error="invalid authored pursuit cop roster";return false;}
    for(unsigned i=0;i<count;++i){
        NativeRacePose placement;
        if(!ReadNativeRacePlacement(a,a.Number(event,0xf124b151u,i),placement,error))return false;
        ai::NativePoliceSpawn spawn;spawn.vehicleName=model;
        spawn.pose.transform[0]=spawn.pose.transform[10]=placement.forward[2];
        spawn.pose.transform[2]=-placement.forward[0];spawn.pose.transform[8]=placement.forward[0];
        std::copy(placement.position.begin(),placement.position.end(),spawn.pose.transform.begin()+12);
        roster.push_back(std::move(spawn));
    }
    return true;
}
}
