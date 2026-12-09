#pragma once
#include <string>

namespace nfs::render {
// BarrierName has already removed its optional leading '*'. This is an exact
// authored name; hasPrefix is the original retag flag, not a wildcard.
struct NativeSceneryGroupRequest {
    std::string name;
    bool hasPrefix=false;
    bool enabled=true;
};
}
