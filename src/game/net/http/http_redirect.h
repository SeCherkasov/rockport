#pragma once

namespace nfs::net {

// Follows the Location in the current response, retaining the native limit.
class HttpRedirect {
public:
    static void Follow(void* request);
};

}  // namespace nfs::net
