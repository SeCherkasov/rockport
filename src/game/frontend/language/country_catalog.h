#pragma once

namespace nfs::frontend {

class CountryCatalog {
public:
    static constexpr unsigned Count = 241;
    static constexpr unsigned Separator = 10;

    static const char* Code(unsigned ordinal);
    static unsigned TextKey(unsigned ordinal);
};

}  // namespace nfs::frontend
