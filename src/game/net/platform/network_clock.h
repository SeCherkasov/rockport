#pragma once

namespace nfs::net {

// The legacy cdecl callers supply one word; the clock does not read it.
unsigned ReadEndpointClock(unsigned endpointWord);

inline unsigned ReadEndpointClock(const void* endpoint) {
    return ReadEndpointClock(reinterpret_cast<unsigned>(endpoint));
}

}  // namespace nfs::net
