#pragma once

#include <cstddef>

namespace nfs::frontend::text_detail {

struct EscapeTag {
    const char* name;
    unsigned short code;
    unsigned short reserved;
};

static_assert(sizeof(EscapeTag) == 8);
static_assert(offsetof(EscapeTag, name) == 0);
static_assert(offsetof(EscapeTag, code) == 4);
static_assert(offsetof(EscapeTag, reserved) == 6);

extern EscapeTag escapeTags[14];

}  // namespace nfs::frontend::text_detail
