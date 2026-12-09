#pragma once

namespace nfs::message {

struct Subscription;

unsigned Subscribe(Subscription& entry, unsigned port);

}  // namespace nfs::message
