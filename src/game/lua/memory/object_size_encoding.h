#pragma once

namespace nfs::lua {

// Compact allocation-size hints and table-capacity exponents used by the VM.
class ObjectSizeEncoding {
public:
    static unsigned Pack(unsigned size);
    static int FloorLog2(unsigned size);
};

}  // namespace nfs::lua
