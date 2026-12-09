#pragma once

namespace nfs::thread {

// Cooperative work performed by a thread while file requests are outstanding.
class ThreadServices {
public:
    static unsigned ServicePendingFiles();
};

}  // namespace nfs::thread
