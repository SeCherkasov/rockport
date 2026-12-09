#pragma once

namespace nfs::input {

// The global index borrows player interfaces; the member at +8 is the token
// carried by the compatibility entries. It never owns or deletes a player.
class PlayerInterfaceRegistry {
public:
    static void* RegisterMember(void* member);
    static void UnregisterMember(void* member);
};

}  // namespace nfs::input
