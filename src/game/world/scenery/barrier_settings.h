#pragma once

#include "core/original.h"

namespace nfs::attrib { struct CollectionHandle; }

namespace nfs::world {

class BarrierScenerySettings {
public:
    static void NFS_THISCALL Apply(attrib::CollectionHandle* settings);

private:
    static const char* ReadOption(attrib::CollectionHandle* settings, unsigned index);
};

} // namespace nfs::world
