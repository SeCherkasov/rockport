#include "game/message/events/event_scratch.h"

namespace nfs::message::detail {
alignas(16) constinit EventScratch eventScratch{};
}  // namespace nfs::message::detail
