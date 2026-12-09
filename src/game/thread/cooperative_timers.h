#pragma once

namespace nfs::thread {

// The sixteen main-thread callbacks driven by the periodic timer's clock.
class CooperativeTimers {
public:
    using Callback = void(unsigned argument, int lateness);

    // Register borrows all four original cells; the period cell is scratch.
    // The result is the raw byte displacement, including the native -20 case.
    static unsigned __attribute__((naked, noipa)) Register(
        Callback* callback, int period, unsigned delay, unsigned argument);
    static unsigned Remove(Callback* callback);
    static void Service();
    // Legacy audio shutdown forwards the service's physical EAX.
    static int ServiceWithNativeReply();
    static void Wait(unsigned ticks);
    static unsigned SetDeadline(unsigned span);
};

}  // namespace nfs::thread
