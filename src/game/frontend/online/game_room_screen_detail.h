#pragma once
#include "game/frontend/online/game_room_screen.h"
namespace nfs::frontend {
struct OnlineGameRoomScreen::Construction {
    OnlineGameRoomScreen* screen;
    void* volatile* setup;
    unsigned credits = 0;
};
} // namespace nfs::frontend
