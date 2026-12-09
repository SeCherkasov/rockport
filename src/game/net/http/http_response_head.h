#pragma once

namespace nfs::net {

// Reads a complete response head from the request's current receive buffer.
class HttpResponseHead {
public:
    // -1: incomplete; -2: invalid protocol (request state becomes failed); 0: read.
    static int Parse(void* request);
};

}  // namespace nfs::net
