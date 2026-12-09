#pragma once

#include "game/input/player/input_player.h"

namespace nfs::input {

struct __attribute__((may_alias)) InputPlayerDrag {
    void Initialize(void* parameters);
    static InputPlayerDrag* Create(void* parameters);

    InputPlayer player;
};

static_assert(sizeof(InputPlayerDrag) == 0x330);

}  // namespace nfs::input
