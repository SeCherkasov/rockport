#pragma once

namespace nfs::sim { struct RegisteredInterface; }
namespace nfs::ai { struct CopManagerFace54; }

namespace nfs::copy {

// The published pointers address embedded interfaces, not whole managers.
extern ::nfs::sim::RegisteredInterface* trafficManagerListener __asm__("trafficManagerListener");
extern ::nfs::ai::CopManagerFace54* copManagerPursuitFace __asm__("copManagerPursuitFace");

namespace raw {
extern unsigned char trafficManagerListener[] __asm__("trafficManagerListener");
extern unsigned char copManagerPursuitFace[] __asm__("copManagerPursuitFace");
}  // namespace raw

namespace at {
inline constexpr unsigned trafficManagerListener = 0x0092C674u;
inline constexpr unsigned copManagerPursuitFace = 0x0092C67Cu;
}  // namespace at

}  // namespace nfs::copy
