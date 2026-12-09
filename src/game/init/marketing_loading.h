#pragma once

namespace nfs::init {

// These steps borrow the existing game-flow state. They do not construct it
// or describe its complete lifetime.
class MarketingLoading {
public:
    static unsigned Poll();
    static unsigned ShowScreen();

private:
    static void ArmWait();
    static unsigned QueueScreen();
};

}  // namespace nfs::init
