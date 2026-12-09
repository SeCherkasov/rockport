#pragma once

namespace nfs::text {

class LocaleTags final {
public:
    static const char* Language();
    static const char* Region();
    static const char* RegionOverrideOrDefault();
};

}  // namespace nfs::text
