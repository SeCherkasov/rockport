#pragma once

namespace nfs::render {

class AdapterTuningTable final {
public:
    static bool Contains(unsigned vendor, unsigned device);
    static float Lookup(unsigned vendor, unsigned device);
};

}  // namespace nfs::render
