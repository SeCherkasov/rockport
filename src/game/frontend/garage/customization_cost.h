#pragma once

namespace nfs::frontend::garage {

class CustomizationCost {
public:
    static int CategoryForId(unsigned id);
    static int ForCategory(unsigned id);
};

}  // namespace nfs::frontend::garage
