#pragma once

#include "game/world/roads/nav_cookie.h"

namespace nfs::world {

// Header of a variable-sized ring. Cookies begin at +0x10, stride 0x40.
struct __attribute__((may_alias)) CookieTrail {
    int count;
    int lastIndex;
    int capacity;
    unsigned unk_0c;

    void Initialize(int slots);
    void Clear();
    NavCookie* NthOldest(unsigned index);
    void Push(const NavCookie& cookie);
};
static_assert(sizeof(CookieTrail) == 0x10);
static_assert(offsetof(CookieTrail, lastIndex) == 0x04);
static_assert(offsetof(CookieTrail, capacity) == 0x08);

struct InlineCookieTrail {
    CookieTrail ring;
    NavCookie cookies[32];
};
static_assert(offsetof(InlineCookieTrail, cookies) == 0x10);
static_assert(sizeof(InlineCookieTrail) == 0x810);

}  // namespace nfs::world
