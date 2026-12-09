#pragma once

namespace nfs::sim {

class CollisionEvents {
public:
    static void AddListener(void* listener, void* owner, const char* name);
    static void AddListenerEntry(void* listener, void* owner, const char* name);

private:
    struct Arguments;
    static void AddIncoming(const volatile Arguments*);
};

}  // namespace nfs::sim
