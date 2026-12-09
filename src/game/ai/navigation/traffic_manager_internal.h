#pragma once
#include "game/ai/navigation/aitrafficmanager.h"

namespace nfs::ai {
// Credits are the constructor/destructor unwind-map indices, not a policy.
struct AITrafficManager::Lifetime {
    AITrafficManager* self;
    bool constructing;
    volatile int credit = -1;
    void* volatile allocatedQueue = nullptr;
    attrib::CollectionHandle localPattern;
};
}
