#pragma once

namespace nfs::message {

struct EventObject;

// A view of the listener registry owned by the existing event manager.
class EventDispatcher {
public:
    explicit EventDispatcher(void* registry) : registry_(registry) {}
    void Deliver(EventObject& event) const;

private:
    void* registry_;
};

}  // namespace nfs::message
