#pragma once

#include "game/message/observers/observer_list.h"

namespace nfs::message {

// Construction copies padding; assignment deliberately preserves it.
Subscription* ConstructSubscriptions(Subscription* destination, unsigned count,
                                     const Subscription* value);
Subscription* CopySubscriptions(const Subscription* first,
                                const Subscription* last,
                                Subscription* destination);
Subscription* AssignSubscriptions(const Subscription* first,
                                  const Subscription* last,
                                  Subscription* destination);
Subscription* AssignSubscriptionsBackward(const Subscription* first,
                                          const Subscription* last,
                                          Subscription* destinationEnd);
Subscription* FillSubscriptions(Subscription* first, const Subscription* last,
                                const Subscription* value);

}  // namespace nfs::message
