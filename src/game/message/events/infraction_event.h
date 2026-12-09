#pragma once

#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) InfractionEvent {
    QueuedEvent event;
    unsigned kind;

    InfractionEvent* Initialize(unsigned value);
};
static_assert(offsetof(InfractionEvent, kind) == 8);
static_assert(sizeof(InfractionEvent) == 0xc);

}  // namespace nfs::message
