#pragma once

namespace nfs::message {

unsigned SubscribePathfinderControl(void* receiver, void* callback, unsigned target);
unsigned SubscribePerpBusted(void* receiver, void* callback, unsigned target);

} // namespace nfs::message
