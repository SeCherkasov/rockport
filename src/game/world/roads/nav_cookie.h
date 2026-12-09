#pragma once

#include <cstddef>

namespace nfs::world {

// A trail record is copied as sixteen words, including its unwritten padding.
struct __attribute__((may_alias)) NavCookie {
    union {
        unsigned words[16];
        struct {
            unsigned unk_00[15];
            unsigned short segmentParameter;
            unsigned short segmentAndDirection;
        };
    };

    void SetSegmentParameter(unsigned parameterWord);
    void SetSegmentNumber(unsigned number);
    void CopyDirectionFrom(const NavCookie& source);
};
static_assert(sizeof(NavCookie) == 0x40);
static_assert(offsetof(NavCookie, segmentParameter) == 0x3c);
static_assert(offsetof(NavCookie, segmentAndDirection) == 0x3e);

}  // namespace nfs::world
