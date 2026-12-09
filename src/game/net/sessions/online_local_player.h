#pragma once

#include "game/sim/player/local_player.h"

namespace nfs::net {

// The 6FCC90 constructor installs the task interface at whole+8. Its
// recorder/task/flag reads in 6F2420 therefore address whole+94/98/9C.
// This is a borrowed view of the existing A0 ScheduledLocalPlayer allocation.
struct __attribute__((may_alias)) OnlineLocalPlayer {
    sim::LocalPlayer player;
    sim::RegisteredInterface worldInterface;
    void* volatile recorder;
    unsigned volatile captureTask;
    volatile unsigned char inputBlocked;
    unsigned char unknown9d[3];

    bool OnTask(unsigned task, float dt);
    static bool NFS_THISCALL OnTaskEntry(void* taskFace, unsigned task,
                                       unsigned dtWord)
        __attribute__((naked, noipa));

private:
    static unsigned long long OnTaskIncoming(OnlineLocalPlayer* player,
                                            volatile unsigned* originalStack,
                                            unsigned capturedTask, unsigned savedEbx)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(sizeof(OnlineLocalPlayer) == 0xa0);
static_assert(offsetof(OnlineLocalPlayer, player) == 0);
static_assert(offsetof(OnlineLocalPlayer, worldInterface) == 0x8c);
static_assert(offsetof(OnlineLocalPlayer, recorder) == 0x94);
static_assert(offsetof(OnlineLocalPlayer, captureTask) == 0x98);
static_assert(offsetof(OnlineLocalPlayer, inputBlocked) == 0x9c);

} // namespace nfs::net
