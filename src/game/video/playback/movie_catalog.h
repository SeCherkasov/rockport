#pragma once

namespace nfs::video {

class MovieCatalog {
public:
    static constexpr unsigned kByteSize = 42u * 8u;
    static int FindCode(const char* name);
};

}  // namespace nfs::video
