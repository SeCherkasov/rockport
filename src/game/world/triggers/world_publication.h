#pragma once

namespace nfs::world { struct WTriggerManager; }

namespace nfs::copy {

extern world::WTriggerManager* publishedWorldTriggerManager __asm__("publishedWorldTriggerManager");
extern void* publishedWorldState __asm__("publishedWorldState");

namespace raw {
extern unsigned char publishedWorldTriggerManager[] __asm__("publishedWorldTriggerManager");
extern unsigned char publishedWorldState[] __asm__("publishedWorldState");
}

namespace at {
inline constexpr unsigned publishedWorldTriggerManager = 0x009b3904u;
inline constexpr unsigned publishedWorldState = 0x009b3918u;
}

}  // namespace nfs::copy
