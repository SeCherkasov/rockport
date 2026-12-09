#pragma once

#include "game/car/render/native_vehicle_draw.h"
#include <algorithm>
#include <vector>

namespace nfs::car {
// Match Add's per-holder substitution before TextureImage's ride-wide table.
// CPU archives retain every record for composition and last-record precedence.
inline std::vector<unsigned> NativeVehicleTextureKeys(
        std::span<const NativeVehicleDraw> draws,
        std::span<const std::pair<unsigned,unsigned>> aliases,
        unsigned compositeKey,std::span<const unsigned> extra = {}) {
    std::vector<unsigned> keys;
    const auto use=[&](unsigned key,std::span<const std::pair<unsigned,unsigned>> local = {}) {
        for(const auto& [source,replacement]:local)if(source==key){key=replacement;break;}
        for(const auto& [source,replacement]:aliases)if(source==key){key=replacement;break;}
        if((!compositeKey || key!=compositeKey) && std::find(keys.begin(),keys.end(),key)==keys.end())keys.push_back(key);
    };
    for(const auto& draw:draws)if(draw.model) {
        for(unsigned key:draw.model->textureKeys)use(key,draw.textureAliases);
        for(unsigned key:draw.model->lightmapKeys)use(key,draw.textureAliases);
        for(const auto& alias:draw.textureAliases)use(alias.first,draw.textureAliases);
    }
    for(const auto& alias:aliases)use(alias.first);
    for(unsigned key:extra)if(key)use(key);
    return keys;
}
}
