#pragma once
#include <string_view>

namespace nfs::frontend {
// Lookup577640's part vocabulary is a save-format schema, not an inventory
// of authored unlocks. The latter is read from each bin's BaselineUnlock.
inline unsigned CareerUnlockSlot(std::string_view name) {
    constexpr struct {std::string_view name;unsigned slot;} slots[]{
        {"brakes",5},{"chassis",6},{"engine",8},{"induction",9},{"nos",10},
        {"tires",4},{"transmission",7},{"bodykit",11},{"decals",50},
        {"hood",14},{"hud",17},{"numbers",43},{"paint",23},{"rims",13},
        {"roofscoop",15},{"spoiler",12},{"tint",18},{"vinyls",40}};
    for(const auto& entry:slots)if(entry.name==name)return entry.slot;
    return 0;
}
}
