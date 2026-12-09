#pragma once

namespace nfs::init {

// Limits concurrent instances while retaining the native retry schedule.
class ProcessInstanceLimit final {
public:
    static bool Exceeds(const char* executableName, int limit);
};

}  // namespace nfs::init
