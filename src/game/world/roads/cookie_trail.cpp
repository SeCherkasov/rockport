#include "game/world/roads/cookie_trail.h"

namespace nfs::world {

void CookieTrail::Initialize(int slots) {
    auto& storage = *static_cast<volatile CookieTrail*>(this);
    storage.count = 0;
    storage.lastIndex = -1;
    storage.capacity = slots;
}

void CookieTrail::Clear() {
    auto& storage = *static_cast<volatile CookieTrail*>(this);
    storage.count = 0;
    storage.lastIndex = -1;
}

// 0x007698a0: comparisons and both divisions are signed; additions wrap.
NavCookie* CookieTrail::NthOldest(unsigned index) {
    auto& storage = *static_cast<volatile CookieTrail*>(this);
    const int limit = storage.capacity;
    const int occupied = storage.count;
    int remainder;
    if (occupied < limit) {
        remainder = static_cast<int>(index) % occupied;
    } else {
        const unsigned base = static_cast<unsigned>(storage.lastIndex);
        remainder = static_cast<int>(base + index + 1u) % limit;
    }
    return reinterpret_cast<NavCookie*>(reinterpret_cast<unsigned char*>(this) +
        0x10u + static_cast<unsigned>(remainder) * 0x40u);
}

// 0x00769900: forward REP preserves even overlapping word-copy behavior.
void CookieTrail::Push(const NavCookie& cookie) {
    auto& storage = *static_cast<volatile CookieTrail*>(this);
    const int next = static_cast<int>(static_cast<unsigned>(storage.lastIndex) + 1u);
    const int limit = storage.capacity;
    const int slot = next % limit;
    const int occupied = storage.count;
    storage.lastIndex = slot;
    if (occupied < limit) storage.count = static_cast<int>(static_cast<unsigned>(occupied) + 1u);
    void* destination = reinterpret_cast<unsigned char*>(this) + 0x10u +
                        static_cast<unsigned>(slot) * 0x40u;
    const void* source = &cookie;
    unsigned words = 16;
    __asm__ volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) : : "memory");
}

}  // namespace nfs::world
