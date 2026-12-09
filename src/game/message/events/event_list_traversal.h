#pragma once

namespace nfs::message {

// Traversal of the serialized list and its 16-byte event descriptors.
// The existing public front owns the stop-byte save/clear/normal restore.
class EventListTraversal {
public:
    static void Run(void* list);

private:
    struct Cursor;
    static void DispatchCurrent(unsigned char* event);
};

} // namespace nfs::message
