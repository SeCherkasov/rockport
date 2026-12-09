#pragma once

namespace nfs::memory {
class AllocationFailurePolicy {
public:
    using Handler = int(unsigned);

    static Handler* CurrentHandler();
    static bool RetriesEnabled();
    static int RequestRetry(unsigned bytes);
};
}
