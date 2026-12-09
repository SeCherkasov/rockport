#pragma once

namespace nfs::runtime {

// Original processor classes select the game's measured-speed scaling policy.
class ProcessorClassification final {
public:
    static void ClassifyByBrand();
    static void ClassifyByFamily();
};

} // namespace nfs::runtime
