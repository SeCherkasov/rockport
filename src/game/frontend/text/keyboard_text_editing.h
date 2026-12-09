#pragma once
#include "game/frontend/text/fekeyboard.h"

namespace nfs::frontend {
// Both native edits publish the Length source at S-c, below two saved words.
struct __attribute__((may_alias)) KeyboardEditArgument { unsigned source; };
static_assert(sizeof(KeyboardEditArgument) == 4);
}  // namespace nfs::frontend
