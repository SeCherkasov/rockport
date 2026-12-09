#pragma once

namespace nfs::net {

// Installs or clears the borrowed peer link's callback/context slots.
// This owner stores the callback address; the event dispatcher owns its ABI.
class PeerHandlerSlots final {
public:
    static int SetMessage(void* link, const void* callback, void* context);
    static int SetJoin(void* link, const void* callback, void* context);
    static int SetLeave(void* link, const void* callback, void* context);
    static int SetClose(void* link, const void* callback, void* context);
};

}  // namespace nfs::net
