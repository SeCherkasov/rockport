#pragma once

namespace nfs::init {

// Starts the existing resource request and arms the marketing loading step.
// The file request owns its callback lifetime; this owner borrows flow state.
class MarketingResourceLoad {
public:
    static unsigned Start();
    static void MarkReady();

private:
    static unsigned RequestResource();
    static unsigned ArmWait(unsigned requestResult);
};

}  // namespace nfs::init
